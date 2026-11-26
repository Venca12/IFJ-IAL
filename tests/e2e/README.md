# End-to-end testy překladače IFJ26

Napodobenina hodnoticích testů: 370 testů ve 22 kategoriích pojmenovaných podle reportu z pokusného odevzdání. Skutečné testy hodnotitelů neznáme. Tyto testy vycházejí ze specifikace a z toho, co report o kategoriích prozrazuje. Počty testů v kategoriích ERR_* a BASE_* odpovídají reportu, kategorie EXT_* a EXTERR_* pokrývají jen naše rozšíření FUNEXP, BOOLTHEN, CONTROL a LAMBDAS.

Vytvořeno s pomocí Claude (Anthropic), 21. 11. 2026, výpis chyb 25. 11. 2026. Do odevzdávaného archivu nepatří (`make zip` bere jen `src/`).

## Spuštění

```sh
make e2e                                  # ./ifj26 na všech testech
make e2e-fake                             # totéž s ./ifj26_fake
make e2e E2E="BASE_FUNC ERR_SYN/004"      # jen vybrané kategorie či testy
make e2e E2E="-v BASE_FLOW/001"           # navíc celé stderr, kód kolem chyby, rozdíl výstupu
make e2e E2E="-k e2e-vystup"              # uloží zdroj, kód, výstup a stderr všech testů
make e2e IC26INT=~/ic26int-linux-x86_64   # interpret jinde než ./ic26int
python3 tests/e2e/run.py -h               # bez make
```

Interpret se hledá v tomto pořadí: `-i`, proměnná `IC26INT`, `./ic26int`, `./ic26int-linux-x86_64`, `PATH`. `ic26int-linux-x86_64` je v gitu uložený bez práva spuštění. Skript v tom případě použije jeho spustitelnou kopii a vypíše o tom poznámku. Natrvalo to spraví `git update-index --chmod=+x ic26int-linux-x86_64` a commit. Stačí Python 3.6 bez dalších balíčků (vyzkoušeno na 3.8, 3.11 a 3.13). Testy běží paralelně (`-j N`, výchozí počet jader, nejvýš 8), výsledek je stejný jako s `-j 1`.

## Co vypíše

Nejdřív tabulku kategorií jako v reportu. Pak u každého neúspěšného testu, proč selhal:

```
  ERR_SYN/004_prolog_underscore                 ocekavano 2      dostal 1/-
      test: import ifj26._ (styl Scaly 2): samotne _ je token, chyba je syntakticka
      prekladac: radek 2: chyba 1: lexikalni chyba
      zdroj r. 2: import ifj26._
  BASE_FLOW/001_if_else_basic                   ocekavano 0      dostal 0/56
      interpret: Error at line: 258 | Operand stack is empty
      kod r. 258: POPS GF@discard
  BASE_VARS/001_val_and_var_inferred            ocekavano 0      dostal 0/0
      prekladac (skoncil 0, ale vypsal): ERROR: gen_eval_expr(): Unexpected node type passed as a parameter (type 13)
      vystup: od bajtu 0 (radek 1) ocekavano b'7', dostal b''
```

| Řádek | Co to je |
|---|---|
| `ocekavano` / `dostal` | návratový kód překladače, za lomítkem interpretu (`-` = nespouštěl se, `SIGSEGV` = pád) |
| `test:` | u chybových testů první řádek testu: co testuje a podle čeho je kód |
| `prekladac:` | řádky stderr překladače, které vypadají jako chyba (`chyba`, `error`, `warning`, sanitizer). Řádky `DEBUG` vynechává. Vypíše je i tehdy, když překladač skončil 0: chyba generátoru, kterou `main` přejde, bývá příčinou toho, co selže potom |
| `zdroj r. N:` | řádek testu, na který ukazuje hláška překladače |
| `interpret:` | stderr `ic26int` |
| `kod r. N:` | instrukce vygenerovaného kódu, na které interpret skončil |
| `vystup:` | kde se výstup poprvé liší: bajt, řádek a kus očekávaného a skutečného výstupu |

Na konci jsou **příčiny selhání od nejčastější**: neúspěšné testy seskupené podle hlášky (bez čísel řádků a jmen proměnných), u každé první tři testy. Tam je vidět, která oprava spraví nejvíc testů.

Přepínače:

- `-v` přidá celé stderr překladače i interpretu, vygenerovaný kód kolem instrukce, na které interpret skončil, a rozdíl výstupu (`diff -u`).
- `-k DIR` uloží ke každému spuštěnému testu (i úspěšnému) zdroj (`.ifj26`), vstup (`.in`), vygenerovaný kód (`.ifjcode`), výstup programu (`.vystup`) a obě stderr (`.prekladac.err`, `.interpret.err`) do `DIR/<KATEGORIE>/`. Soubory téhož testu z předchozího běhu nejdřív smaže. Na konci vypíše celou cestu. Relativní cesta se počítá od kořene repa, takže `-k e2e-vystup` je vidět i v IDE (`e2e-vystup/` patří do `.gitignore`). Do `tests/e2e` ukládat nejde. Ručně se pak spustí `./ic26int-linux-x86_64 e2e-vystup/BASE_FLOW/001_if_else_basic.ifjcode`.
- `-q` vypíše jen tabulku.
- `-t S` je časový limit na jedno spuštění (výchozí 5 s).

## Návratový kód

| Kód | Význam |
|---|---|
| 0 | všechny testy prošly |
| 1 | některé testy neprošly. Výsledek je nad tím, poslední řádek je `Vysledek: neproslo N z M testu`. `make` pod to vypíše `make: *** [Makefile:73: e2e] Error 1`, to k tomu patří a nic dalšího to neznamená |
| 2 | testy se vůbec nespustily: chybí překladač, interpret nejde spustit, do adresáře pro `-k` nejde zapisovat. Důvod je na řádku `chyba:` nad hláškou `make`, ta pak končí `Error 2` |

## Formát testu

| Soubor | Obsah |
|---|---|
| `NNN_jmeno.ifj26` | zdrojový program, na prvním řádku komentář, co test zkouší |
| `.code` | očekávaný návratový kód překladače: `2`, nebo více přípustných `1,2`; u programu, který se má přeložit a spustit, `0`, případně `0/40` (přeloží se, interpret skončí kódem 40) |
| `.in` | standardní vstup programu (jen pokud nějaký je) |
| `.out` | přesný očekávaný výstup (porovnává se bajt po bajtu) |

Nový test se přidá prostě dalšími soubory ve stejném tvaru.

## Jak byly ověřeny

- Očekávané výstupy byly psané ručně a porovnané s nezávislým referenčním interpretem IFJ26, jehož vestavěné funkce kopírují `ifj26.scala` z e-learningu.
- Formáty výpisu a čtení (`WRITE` jako `%a`, `FLOAT2STR`, `READ`) byly vyzkoušené přímo na `ic26int`.
- Chybové testy byly porovnané s naším lexerem a parserem. Ty v pokusném odevzdání prošly ERR_LEX 28/28 a ERR_SYN 52/54 a tady dávají přesně totéž. Typové chyby (kódy 5 a 6) takto ověřit nešlo, ty stojí jen na specifikaci.
- Kde spec připouští dvě rozumné kategorie, test přijímá obě (`1,2`, `2,6`, `3,7`).

## Na co si dát pozor

- **ERR_SYN 004 a 045** (samotné `_`) čekají 2, náš lexer vrací 1. Spec 1.1: „Samotné podtržítko není identifikátor a využito bude v rozšířeních.“ Lexer ho tedy má vrátit jako token a chybu ohlásí parser. Odpovídají dvěma ERR_SYN testům, které v pokusném odevzdání selhaly (32 a 64, čekají 2, dostaly 1). Jistota to není: report u testu 32 ukazuje řádek 1, a to sedí na `import ifj26._`, ale i na víceřádkový blokový komentář začínající na řádku 1 s tokenem za koncem (lexer hlásí řádek, kde komentář začal). Proto ERR_LEX 027 přijímá 1 i 2.
- **Jedna chybná instrukce kdekoli shodí všechny programy.** `ic26int` nejdřív načte a zkontroluje celý soubor. `EXIT 40` místo `EXIT int@40` ve vestavěném `subStr` (v `main` ještě 25. 11. ve 4:54) proto ukončí chybou 51 každý program, i ten, který `subStr` nevolá.
- **ERR_SYN 040** (`a < b < c`) musí skončit chybou. Starý `tests/fake_expr.c` ho propustí, `src/expr.c` nesmí.
- **Celočíselné dělení:** `ic26int` dělí `IDIV` k nule, stejně jako IFJ26 (`-7 / 2 == -3`). Popis instrukce ve specifikaci sice uvádí −∞, interpret se tak ale nechová. Stačí tedy samotné `IDIV`.
- **`READ`** vrací pro int, float a bool při chybném vstupu i po EOF `nil`, ten je potřeba převést na `0`, `0.0` nebo `false`. `READ string` po EOF vrací prázdný řetězec.
- **`FLOAT2STR`** dává vždy dvě desetinná místa (`2.0` → `"2.00"`).
- **`DEFVAR` v cyklu:** druhé `DEFVAR` téže proměnné je chyba interpretu 52 (BASE_VARS `definition_inside_loop`, BASE_FLOW `nested_while`).
- **Převod Int → Double** u parametrů, návratového typu, `val` s typem, přiřazení, větví if-výrazu a porovnání Int s Double. Bez převodu skončí interpret chybou 53.
