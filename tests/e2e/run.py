#!/usr/bin/env python3
"""End-to-end tests of the IFJ26 compiler, grouped into the categories of the evaluation report.

Every test is tests/e2e/<CATEGORY>/<name>.ifj26 with
  <name>.code  expected exit code of the compiler (e.g. "2" or "1,2"); for a program that has to compile and run,
               "0" or "0/<interpreter exit code>" (e.g. "0/40" = compiles, ends with runtime error 40)
  <name>.in    standard input of the compiled program (optional)
  <name>.out   expected standard output of the compiled program (only for "0" and "0/0")

Usage (from the repository root):
  python3 tests/e2e/run.py                      all tests with ./ifj26 and ic26int
  python3 tests/e2e/run.py ERR_SYN BASE_FUNC    only categories (or parts of test names) given
  python3 tests/e2e/run.py -v ERR_SYN/004       details: whole stderr, generated code around the error, output diff
Options: -c/--compiler PATH (default ./ifj26), -i/--interpreter PATH (default $IC26INT, ./ic26int,
         ./ic26int-linux-x86_64 or either name in PATH), -t/--timeout SECONDS (default 5),
         -j/--jobs N (tests run in parallel, default number of CPUs, at most 8),
         -k/--keep DIR (save source, generated code, output and stderr of every test run into DIR),
         -q/--quiet (only the table)

For every failed test the runner prints why it failed:
  prekladac: the compiler's error lines (lines with chyba/error, also when it exits 0) and the source line it names
  interpret: the interpreter's message and the instruction of the generated code it stopped at
  vystup:    where the output first differs from the expected one
At the end the failures are grouped by cause, most frequent first.

Exit code: 0 all tests passed, 1 some tests failed (make reports it as "Error 1"), 2 the tests could not run
(the reason is on the "chyba:" line above). An interpreter without the execute bit (ic26int-linux-x86_64 is
stored in git that way) is run from an executable copy.

Authored with Claude (Anthropic) as a testing tool, 2026-11-21, error reporting 2026-11-25.
"""
import argparse
import difflib
import errno
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
from collections import OrderedDict
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ORDER = ["ERR_LEX", "ERR_SYN", "ERR_SEM_TYPE", "ERR_SEM_DEF", "ERR_SEM_OTHER", "ERR_RUNTIME", "BASE_LEXSYN",
         "BASE_FUNC", "BASE_FLOW", "BASE_BUILTIN", "BASE_EXPR", "BASE_VARS", "BASE_PROGRAM", "EXT_FUNEXP",
         "EXT_BOOLTHEN", "EXT_CONTROL", "EXT_LAMBDAS", "EXT_MIX", "EXTERR_FUNEXP", "EXTERR_BOOLTHEN",
         "EXTERR_CONTROL", "EXTERR_LAMBDAS"]
ERROR_LINE = re.compile(r"chyba|error|warning|sanitizer|segmentation|abort|assert", re.IGNORECASE)
INDENT = "      "


class SetupError(Exception):
    """The tests cannot run at all (missing or broken compiler or interpreter)."""


def fail(message):
    print(f"chyba: {message}", file=sys.stderr)
    sys.exit(2)


def find_interpreter(given):
    if given:
        return given
    if os.environ.get("IC26INT"):
        return os.environ["IC26INT"]
    for name in ("ic26int", "ic26int-linux-x86_64"):
        if os.path.exists("./" + name):
            return "./" + name
    return shutil.which("ic26int") or shutil.which("ic26int-linux-x86_64")


def prepare_interpreter(path, tmpdir):
    """Returns a runnable interpreter: the given one, or an executable copy if it lacks the execute bit.
    Runs it once on an empty program so that a broken interpreter stops the tests with one clear message."""
    runnable = shutil.which(path)
    if not runnable:
        if not os.path.isfile(path):
            raise SetupError(f"interpret {path} neexistuje")
        runnable = os.path.join(tmpdir, "ic26int")
        shutil.copyfile(path, runnable)
        os.chmod(runnable, 0o755)
        print(f"pozn.: {path} nema pravo spusteni, testy pouziji jeho spustitelnou kopii"
              f" (natrvalo: chmod +x {path})", file=sys.stderr)
    probe = os.path.join(tmpdir, "probe.code")
    with open(probe, "w") as f:
        f.write(".IFJcode26\n")
    try:
        check = run([runnable, probe], b"", 10)
    except (OSError, subprocess.TimeoutExpired) as error:
        hint = " (ic26int je program pro Linux x86_64)" if getattr(error, "errno", None) == errno.ENOEXEC else ""
        raise SetupError(f"interpret {path} nejde spustit: {error}{hint}")
    if check.returncode != 0:
        said = (text_lines(check.stderr) or ["nic nevypsal"])[0]
        raise SetupError(f"interpret {path} skoncil {show_rc(check.returncode)} i na prazdnem programu: {said}")
    return runnable


def run(cmd, data, timeout):
    """subprocess.run with captured output (works with Python 3.6 too)."""
    return subprocess.run(cmd, input=data, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout)


def read(path, binary=False):
    if not os.path.exists(path):
        return b"" if binary else ""
    with open(path, "rb" if binary else "r") as f:
        return f.read()


def parse_code(text):
    """'2' -> ({2}, None); '1,2' -> ({1, 2}, None); '0' -> ({0}, 0); '0/40' -> ({0}, 40)."""
    text = text.strip()
    if "/" in text:
        comp, interp = text.split("/")
        return {int(x) for x in comp.split(",")}, int(interp)
    codes = {int(x) for x in text.split(",")}
    return codes, (0 if codes == {0} else None)


def show_rc(code):
    """Exit code as text; a negative code (killed by a signal) as the signal's name."""
    if code < 0:
        try:
            return signal.Signals(-code).name
        except ValueError:
            return f"signal {-code}"
    return str(code)


def text_lines(data):
    return [line.rstrip() for line in data.decode(errors="replace").splitlines() if line.strip()]


def error_lines(stderr, limit=3):
    """The lines worth showing from a stderr: those that look like an error, not debugging output."""
    lines = text_lines(stderr)
    found = [line for line in lines if ERROR_LINE.search(line) and not line.startswith("DEBUG")]
    unique = list(OrderedDict.fromkeys(found))
    return [line[:160] for line in unique[:limit]]


def line_of(lines, number):
    if 1 <= number <= len(lines):
        return lines[number - 1].strip()
    return None


def source_line(src_lines, messages):
    """'zdroj r. N: ...' for the first message naming a line of the source ('radek N' or 'line N')."""
    for message in messages:
        match = re.search(r"(?:radek|line)\s*:?\s*(\d+)", message, re.IGNORECASE)
        if match:
            text = line_of(src_lines, int(match.group(1)))
            if text:
                return f"zdroj r. {match.group(1)}: {text[:120]}"
    return None


def code_context(code_lines, number, around=4):
    start, end = max(1, number - around), min(len(code_lines), number + around)
    return "\n".join(f"{'>>' if i == number else '  '} {i:5}  {code_lines[i - 1]}" for i in range(start, end + 1))


def normalize(text):
    """Text of a cause without the parts that differ test by test (line numbers, names, labels)."""
    text = re.sub(r"\b(radek|line:?|r\.|bajtu)\s*(\d+)", r"\1 N", text)
    text = re.sub(r"\b(LF|TF)@\S+", r"\1@...", text)
    text = re.sub(r"\"[^\"]*\"", '"..."', text)
    text = re.sub(r"'[^']*'", "'...'", text)
    return text


def description(test):
    """The first line of the test, a comment saying what the test checks."""
    with open(test["path"] + ".ifj26", errors="replace") as f:
        first = f.readline().strip()
    return first[2:].strip() if first.startswith("//") else None


def interpreter_line(messages):
    """Line of the generated code the interpreter stopped at: 'Error at line: N' or 'N.C-C: syntax error'."""
    for message in messages:
        match = re.search(r"line:?\s*(\d+)", message) or re.match(r"(\d+)\.\d+(?:-\d+)?:", message)
        if match:
            return int(match.group(1))
    return None


def run_test(test, args, workdir):
    """Runs one test. Returns a dict: passed, actual ('C/I'), info (lines for the list), group (cause),
    details (text for -v) and files (artifacts for --keep)."""
    result = {"passed": False, "actual": "", "info": [], "group": "", "details": [], "files": {}}
    src = read(test["path"] + ".ifj26", binary=True)
    src_lines = src.decode(errors="replace").splitlines()
    comp_codes, interp_code = parse_code(read(test["path"] + ".code"))
    expected_error = comp_codes != {0} or interp_code not in (None, 0)
    about = description(test) if expected_error else None
    result["info"] = [f"test: {about}"] if about else []

    try:
        comp = run([args.compiler], src, args.timeout)
    except subprocess.TimeoutExpired:
        result["info"].append("prekladac se zacyklil (timeout)")
        result.update(actual="timeout/-", group="prekladac se zacyklil")
        return result
    except OSError as error:
        raise SetupError(f"prekladac {args.compiler} nejde spustit: {error}")

    comp_errors = error_lines(comp.stderr)
    result["files"].update({"ifj26": src, "prekladac.err": comp.stderr, "ifjcode": comp.stdout})
    result["details"].append("--- stderr prekladace:\n" + (comp.stderr.decode(errors="replace").rstrip() or "(prazdny)"))
    result["actual"] = f"{show_rc(comp.returncode)}/-"

    if comp.returncode not in comp_codes:
        wanted = ",".join(str(c) for c in sorted(comp_codes))
        if comp.returncode == 0:
            result["info"].append(f"prekladac: program prijal, chybu {wanted} nenahlasil")
            result["group"] = f"prekladac neohlasil chybu {wanted}"
            return result
        shown = comp_errors or text_lines(comp.stderr)[-1:] or ["(nic nevypsal)"]
        result["info"] += [f"prekladac: {line}" for line in shown]
        where = source_line(src_lines, shown)
        if where:
            result["info"].append(where)
        instead = f" misto {wanted}" if wanted != "0" else ""
        result["group"] = f"prekladac {show_rc(comp.returncode)}{instead}: {normalize(shown[0])}"
        return result
    if interp_code is None:  # an error test: the compiler code is all that matters
        result["passed"] = True
        return result

    # the program compiled; errors the compiler printed anyway (e.g. an internal error of the generator
    # that main ignores) are the likely cause of whatever goes wrong next
    compiler_said = [f"prekladac (skoncil 0, ale vypsal): {line}" for line in comp_errors]
    code_lines = comp.stdout.decode(errors="replace").splitlines()
    code_file = os.path.join(workdir, "prog.code")
    with open(code_file, "wb") as f:
        f.write(comp.stdout)
    stdin = read(test["path"] + ".in", binary=True)
    if stdin:
        result["files"]["in"] = stdin
    try:
        prog = run([args.interpreter, code_file], stdin, args.timeout)
    except subprocess.TimeoutExpired:
        result["info"] += compiler_said + ["program se zacyklil (timeout)"]
        result["group"] = "prekladac: " + normalize(comp_errors[0]) if comp_errors else "program se zacyklil"
        result["actual"] = f"{comp.returncode}/timeout"
        return result
    except OSError as error:
        raise SetupError(f"interpret {args.interpreter} nejde spustit: {error}")
    result["actual"] = f"{comp.returncode}/{show_rc(prog.returncode)}"
    result["files"].update({"vystup": prog.stdout, "interpret.err": prog.stderr})
    result["details"].append("--- stderr interpretu:\n" + (prog.stderr.decode(errors="replace").rstrip() or "(prazdny)"))

    if prog.returncode != interp_code:
        info = result["info"] + compiler_said
        if prog.returncode == 0:
            printed = f", vypsal {prog.stdout[:40]!r}" if prog.stdout else ""
            info.append(f"interpret: program dobehl bez chyby, mel skoncit {interp_code}{printed}")
            reason = f"program dobehl bez chyby (mel skoncit {interp_code})"
            instr = None
        else:
            messages = text_lines(prog.stderr)
            info.append(f"interpret: {' | '.join(m[:120] for m in messages[:3]) or '(nic nevypsal)'}")
            reason = next((m for m in reversed(messages) if not m.startswith("Error at line")), "")
            reason = f"interpret {show_rc(prog.returncode)}: {reason}"
            number = interpreter_line(messages)
            instr = line_of(code_lines, number) if number else None
            if instr is not None:
                info.append(f"kod r. {number}: {instr}")
                result["details"].append(f"--- vygenerovany kod kolem r. {number}:\n" + code_context(code_lines, number))
        result["info"] = info
        if comp_errors:
            result["group"] = "prekladac: " + normalize(comp_errors[0])
        else:
            result["group"] = reason + (f" na {normalize(instr)}" if instr else "")
        return result
    if interp_code != 0:  # runtime error tests do not compare the output
        result["passed"] = True
        return result

    expected = read(test["path"] + ".out", binary=True)
    if prog.stdout == expected:
        result["passed"] = True
        return result
    pos = next((i for i, (a, b) in enumerate(zip(prog.stdout, expected)) if a != b),
               min(len(prog.stdout), len(expected)))
    out_line = expected[:pos].count(b"\n") + 1
    start = max(0, pos - 10)
    result["info"] += compiler_said + [
        f"vystup: od bajtu {pos} (radek {out_line}) ocekavano {expected[start:pos + 20]!r}, dostal {prog.stdout[start:pos + 20]!r}"]
    if comp_errors:
        result["group"] = "prekladac: " + normalize(comp_errors[0])
    else:
        result["group"] = "program nic nevypsal" if not prog.stdout else "program vypsal neco jineho"
    diff = list(difflib.unified_diff(expected.decode(errors="replace").splitlines(),
                                     prog.stdout.decode(errors="replace").splitlines(),
                                     "ocekavany vystup", "skutecny vystup", n=2, lineterm=""))
    result["details"].append("--- rozdil vystupu:\n" + "\n".join(diff[:40]) + ("\n..." if len(diff) > 40 else ""))
    return result


def collect(filters):
    tests = []
    for category in sorted(os.listdir(HERE), key=lambda c: (ORDER.index(c) if c in ORDER else 99, c)):
        cat_dir = os.path.join(HERE, category)
        if not os.path.isdir(cat_dir):
            continue
        for name in sorted(os.listdir(cat_dir)):
            if not name.endswith(".ifj26"):
                continue
            base = name[:-len(".ifj26")]
            full = f"{category}/{base}"
            if filters and not any(f in full for f in filters):
                continue
            tests.append({"category": category, "name": full, "path": os.path.join(cat_dir, base)})
    return tests


KEPT = ("ifj26", "in", "ifjcode", "vystup", "prekladac.err", "interpret.err")


def keep_files(directory, test, result):
    """Saves the files of one test into DIR/<CATEGORY>/; files left there by an earlier run are removed first."""
    target = os.path.join(directory, test["name"])
    try:
        os.makedirs(os.path.dirname(target), exist_ok=True)
        for suffix in KEPT:
            if os.path.exists(f"{target}.{suffix}"):
                os.remove(f"{target}.{suffix}")
        for suffix, data in result["files"].items():
            with open(f"{target}.{suffix}", "wb") as f:
                f.write(data)
    except OSError as error:
        fail(f"nejde ulozit soubory pro -k: {error}")


def main():
    parser = argparse.ArgumentParser(description="End-to-end testy prekladace IFJ26")
    parser.add_argument("filters", nargs="*", help="kategorie nebo casti jmen testu")
    parser.add_argument("-c", "--compiler", default="./ifj26")
    parser.add_argument("-i", "--interpreter", default=None)
    parser.add_argument("-t", "--timeout", type=float, default=5.0)
    parser.add_argument("-j", "--jobs", type=int, default=min(8, os.cpu_count() or 1), help="paralelne bezicich testu")
    parser.add_argument("-k", "--keep", metavar="DIR", help="ulozit zdroj, kod, vystup a stderr vsech testu do DIR")
    parser.add_argument("-v", "--verbose", action="store_true", help="podrobnosti u neuspesnych testu")
    parser.add_argument("-q", "--quiet", action="store_true", help="jen tabulka kategorii")
    args = parser.parse_args()
    args.interpreter = find_interpreter(args.interpreter)
    if not shutil.which(args.compiler):
        fail(f"prekladac {args.compiler} neexistuje nebo neni spustitelny (make, nebo -c CESTA)")

    tests = collect(args.filters)
    if not tests:
        fail("zadny test neodpovida filtru")
    needs_interpreter = any(parse_code(read(t["path"] + ".code"))[1] is not None for t in tests)
    if needs_interpreter and not args.interpreter:
        fail("interpret nenalezen: nastav IC26INT=/cesta/k/ic26int, dej ic26int do PATH, nebo pouzij -i")
    if args.keep:
        keep = os.path.abspath(args.keep)
        if keep == HERE or keep.startswith(HERE + os.sep):
            fail(f"-k {args.keep} miri do adresare s testy, zvol jiny (-k e2e-vystup)")
        try:
            os.makedirs(args.keep, exist_ok=True)
        except OSError as error:
            fail(f"adresar {args.keep} pro -k nejde vytvorit: {error}")
        if not os.access(args.keep, os.W_OK):
            fail(f"do adresare {args.keep} nejde zapisovat, zvol jiny (-k ./e2e-vystup)")

    try:
        with tempfile.TemporaryDirectory() as tmpdir:
            if needs_interpreter:
                args.interpreter = prepare_interpreter(args.interpreter, tmpdir)

            def job(item):
                index, test = item
                workdir = os.path.join(tmpdir, str(index))
                os.mkdir(workdir)
                return run_test(test, args, workdir)
            with ThreadPoolExecutor(max(1, args.jobs)) as pool:
                outcomes = list(pool.map(job, enumerate(tests)))
    except SetupError as error:
        fail(str(error))

    results = OrderedDict()
    failures = []
    for test, outcome in zip(tests, outcomes):
        ok, total = results.get(test["category"], (0, 0))
        results[test["category"]] = (ok + outcome["passed"], total + 1)
        if not outcome["passed"]:
            failures.append((test, outcome))
        if args.keep:
            keep_files(args.keep, test, outcome)

    print(f"{'Kategorie':<17} {'Proslo':>9} {'Uspesnost':>10}")
    all_ok = all_total = 0
    for category, (ok, total) in results.items():
        print(f"{category:<17} {f'{ok}/{total}':>9} {100.0 * ok / total:>9.2f} %")
        all_ok, all_total = all_ok + ok, all_total + total
    print(f"{'CELKEM':<17} {f'{all_ok}/{all_total}':>9} {100.0 * all_ok / all_total:>9.2f} %")

    if failures and not args.quiet:
        print("\nNeuspesne testy (ocekavano / dostal: navratovy kod prekladace/interpretu)")
        print("  prekladac: a interpret: jsou jejich stderr, zdroj r. N je radek testu z chybove hlasky,")
        print("  kod r. N je instrukce vygenerovaneho kodu, na ktere interpret skoncil")
        for test, outcome in failures:
            expected = read(test["path"] + ".code").strip()
            print(f"  {test['name']:<45} ocekavano {expected:<6} dostal {outcome['actual']}")
            for line in outcome["info"]:
                print(INDENT + line)
            if args.verbose:
                for block in outcome["details"]:
                    print(INDENT + block.replace("\n", "\n" + INDENT))
                print()

        groups = OrderedDict()
        for test, outcome in failures:
            groups.setdefault(outcome["group"] or "?", []).append(test["name"])
        ranked = sorted(groups.items(), key=lambda item: -len(item[1]))
        print("\nPriciny selhani od nejcastejsi (pocet testu, prvni priklady):")
        shown = ranked if len(ranked) <= 20 else ranked[:15]
        for cause, names in shown:
            print(f"  {len(names):>4}  {cause[:110]}\n{INDENT}{', '.join(names[:3])}")
        if len(shown) < len(ranked):
            rest = sum(len(names) for _, names in ranked[len(shown):])
            print(f"{INDENT}zbyvajici priciny (pocet testu: {rest}) viz seznam vyse")
    if args.keep:
        print(f"\nSoubory {len(tests)} testu jsou v {os.path.abspath(args.keep)}/<KATEGORIE>/<test>.*:"
              " zdroj .ifj26, vstup .in, vygenerovany kod .ifjcode, vystup programu .vystup,"
              " stderr .prekladac.err a .interpret.err")
    if failures:
        print(f"\nVysledek: neproslo {len(failures)} z {all_total} testu, proto navratovy kod 1"
              " (make ho hlasi jako Error 1)")
        sys.exit(1)
    print(f"\nVysledek: vsechny testy prosly ({all_total}/{all_total})")


if __name__ == "__main__":
    main()
