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
  python3 tests/e2e/run.py -v ERR_SYN/004       details: compiler stderr, generated code, output diff
Options: -c/--compiler PATH (default ./ifj26), -i/--interpreter PATH (default $IC26INT, ./ic26int,
         ./ic26int-linux-x86_64 or either name in PATH),
         -t/--timeout SECONDS (default 5), -q/--quiet (only the table)

Authored with Claude (Anthropic) as a testing tool, 2026-11-21.
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ORDER = ["ERR_LEX", "ERR_SYN", "ERR_SEM_TYPE", "ERR_SEM_DEF", "ERR_SEM_OTHER", "ERR_RUNTIME", "BASE_LEXSYN",
         "BASE_FUNC", "BASE_FLOW", "BASE_BUILTIN", "BASE_EXPR", "BASE_VARS", "BASE_PROGRAM", "EXT_FUNEXP",
         "EXT_BOOLTHEN", "EXT_CONTROL", "EXT_LAMBDAS", "EXT_MIX", "EXTERR_FUNEXP", "EXTERR_BOOLTHEN",
         "EXTERR_CONTROL", "EXTERR_LAMBDAS"]


def find_interpreter(given):
    if given:
        return given
    if os.environ.get("IC26INT"):
        return os.environ["IC26INT"]
    for name in ("ic26int", "ic26int-linux-x86_64"):
        if os.path.exists("./" + name):
            return "./" + name
    return shutil.which("ic26int") or shutil.which("ic26int-linux-x86_64")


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


def first_line(data):
    for line in data.decode(errors="replace").splitlines():
        if line.strip():
            return line.strip()[:100]
    return ""


def run_test(test, args, tmpdir):
    """Returns (passed, actual 'C/I', note, details)."""
    src = read(test["path"] + ".ifj26", binary=True)
    comp_codes, interp_code = parse_code(read(test["path"] + ".code"))
    try:
        comp = run([args.compiler], src, args.timeout)
    except subprocess.TimeoutExpired:
        return False, "timeout/-", "prekladac se zacyklil", ""
    except OSError as error:
        sys.exit(f"nelze spustit prekladac {args.compiler}: {error}")
    details = "--- stderr prekladace:\n" + comp.stderr.decode(errors="replace")
    actual = f"{comp.returncode}/-"
    if comp.returncode not in comp_codes:
        return False, actual, first_line(comp.stderr), details
    if interp_code is None:  # an error test: the compiler code is all that matters
        return True, actual, "", details

    code_file = os.path.join(tmpdir, "prog.code")
    with open(code_file, "wb") as f:
        f.write(comp.stdout)
    details += "--- vygenerovany kod (zacatek):\n" + "\n".join(comp.stdout.decode(errors="replace").splitlines()[:40])
    stdin = read(test["path"] + ".in", binary=True)
    try:
        prog = run([args.interpreter, code_file], stdin, args.timeout)
    except subprocess.TimeoutExpired:
        return False, f"{comp.returncode}/timeout", "program se zacyklil", details
    except OSError as error:
        sys.exit(f"nelze spustit interpret {args.interpreter}: {error} (je spustitelny? chmod +x)")
    actual = f"{comp.returncode}/{prog.returncode}"
    details += "\n--- stderr interpretu:\n" + prog.stderr.decode(errors="replace")
    if prog.returncode != interp_code:
        return False, actual, first_line(prog.stderr), details
    if interp_code != 0:  # runtime error tests do not compare the output
        return True, actual, "", details
    expected = read(test["path"] + ".out", binary=True)
    if prog.stdout != expected:
        pos = next((i for i, (a, b) in enumerate(zip(prog.stdout, expected)) if a != b),
                   min(len(prog.stdout), len(expected)))
        note = (f"vystup se lisi od bajtu {pos}: ocekavano {expected[pos:pos + 25]!r}, "
                f"dostal {prog.stdout[pos:pos + 25]!r}")
        details += f"\n--- ocekavany vystup:\n{expected.decode(errors='replace')}\n--- skutecny vystup:\n" \
                   f"{prog.stdout.decode(errors='replace')}"
        return False, actual, note, details
    return True, actual, "", details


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


def main():
    parser = argparse.ArgumentParser(description="End-to-end testy prekladace IFJ26")
    parser.add_argument("filters", nargs="*", help="kategorie nebo casti jmen testu")
    parser.add_argument("-c", "--compiler", default="./ifj26")
    parser.add_argument("-i", "--interpreter", default=None)
    parser.add_argument("-t", "--timeout", type=float, default=5.0)
    parser.add_argument("-v", "--verbose", action="store_true", help="podrobnosti u neuspesnych testu")
    parser.add_argument("-q", "--quiet", action="store_true", help="jen tabulka kategorii")
    args = parser.parse_args()
    args.interpreter = find_interpreter(args.interpreter)

    tests = collect(args.filters)
    if not tests:
        sys.exit("zadny test neodpovida filtru")
    needs_interpreter = any(parse_code(read(t["path"] + ".code"))[1] is not None for t in tests)
    if needs_interpreter and not args.interpreter:
        sys.exit("interpret nenalezen: nastav IC26INT=/cesta/k/ic26int, dej ic26int do PATH, nebo pouzij -i")

    results = {}
    failures = []
    with tempfile.TemporaryDirectory() as tmpdir:
        for test in tests:
            passed, actual, note, details = run_test(test, args, tmpdir)
            ok, total = results.get(test["category"], (0, 0))
            results[test["category"]] = (ok + passed, total + 1)
            if not passed:
                failures.append((test, actual, note, details))

    print(f"{'Kategorie':<17} {'Proslo':>9} {'Uspesnost':>10}")
    all_ok = all_total = 0
    for category, (ok, total) in results.items():
        print(f"{category:<17} {f'{ok}/{total}':>9} {100.0 * ok / total:>9.2f} %")
        all_ok, all_total = all_ok + ok, all_total + total
    print(f"{'CELKEM':<17} {f'{all_ok}/{all_total}':>9} {100.0 * all_ok / all_total:>9.2f} %")

    if failures and not args.quiet:
        print("\nNeuspesne testy (ocekavano prekladac/interpret, skutecnost):")
        for test, actual, note, details in failures:
            expected = read(test["path"] + ".code").strip()
            print(f"  {test['name']:<45} ocekavano {expected:<6} dostal {actual:<9} {note}")
            if args.verbose:
                print("    " + details.replace("\n", "\n    "))
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
