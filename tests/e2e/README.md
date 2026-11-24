# End-to-end testy překladače IFJ26

Napodobenina hodnoticích testů: 370 testů ve 22 kategoriích pojmenovaných podle reportu z pokusného odevzdání. Skutečné testy hodnotitelů neznáme. Tyto testy vycházejí ze specifikace a z toho, co report o kategoriích prozrazuje. Počty testů v kategoriích ERR_* a BASE_* odpovídají reportu, kategorie EXT_* a EXTERR_* pokrývají jen naše rozšíření FUNEXP, BOOLTHEN, CONTROL a LAMBDAS.

Vytvořeno s pomocí Claude (Anthropic), 21. 11. 2026. Do odevzdávaného archivu nepatří (`make zip` bere jen `src/`).

## Spuštění

```sh
make e2e                                  # ./ifj26 na všech testech
make e2e-fake                             # totéž s ./ifj26_fake
make e2e E2E="-v BASE_FUNC ERR_SYN/004"   # jen vybrané kategorie či testy, s podrobnostmi
make e2e IC26INT=~/ic26int-linux-x86_64   # interpret jinde než ./ic26int
python3 tests/e2e/run.py -h               # bez make
```

Interpret se hledá v tomto pořadí: `-i`, proměnná `IC26INT`, `./ic26int`, `./ic26int-linux-x86_64`, `PATH`. Musí být spustitelný (`chmod +x`). Stačí Python 3.6 bez dalších balíčků.

Výstupem je tabulka kategorií jako v reportu a seznam neúspěšných testů ve tvaru `očekáváno` / `dostal překladač/interpret`. Přepínač `-v` u nich vypíše stderr překladače, začátek vygenerovaného kódu, stderr interpretu a rozdíl výstupu.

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

- **ERR_SYN 004 a 045** (samotné `_`) čekají 2, náš lexer vrací 1. Nejspíš jde o testy 32 a 64 z reportu.
- **ERR_SYN 040** (`a < b < c`) musí skončit chybou. Starý `tests/fake_expr.c` ho propustí, `src/expr.c` nesmí.
- **Celočíselné dělení:** `ic26int` dělí `IDIV` k nule, stejně jako IFJ26 (`-7 / 2 == -3`). Popis instrukce ve specifikaci sice uvádí −∞, interpret se tak ale nechová. Stačí tedy samotné `IDIV`.
- **`READ`** vrací pro int, float a bool při chybném vstupu i po EOF `nil`, ten je potřeba převést na `0`, `0.0` nebo `false`. `READ string` po EOF vrací prázdný řetězec.
- **`FLOAT2STR`** dává vždy dvě desetinná místa (`2.0` → `"2.00"`).
- **`DEFVAR` v cyklu:** druhé `DEFVAR` téže proměnné je chyba interpretu 52 (BASE_VARS `definition_inside_loop`, BASE_FLOW `nested_while`).
- **Převod Int → Double** u parametrů, návratového typu, `val` s typem, přiřazení, větví if-výrazu a porovnání Int s Double. Bez převodu skončí interpret chybou 53.
