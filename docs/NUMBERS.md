# Zahlen in AmigaBASIC

Gemessen am 1.1.2027 mit dem Original unter Kickstart 1.3 (emulierter 68000, `tools/run-amigabasic.ps1`). Programme: `tests/amigabasic/arith.bas`, `format.bas`, `numbers.bas`. Alle Ergebnisse: `tests/amigabasic/original/arith.out`, `format.out`, `numbers.asc`. Die Regeln unten fassen diese Messwerte zusammen und gelten nur so weit, wie dort gemessen wurde.

## Typen
| Typ | Zeichen | Gemessen |
|---|---|---|
| INTEGER | `%` | -32768 bis 32767 |
| LONG | `&` | -2147483648 bis 2147483647 |
| SINGLE | `!` | IEEE, 32 Bit, 7 Stellen in der Ausgabe |
| DOUBLE | `#` | IEEE, 64 Bit, 16 Stellen in der Ausgabe |

Konstanten ohne Typzeichen: Ganzzahlen werden INTEGER, LONG oder DOUBLE, je nach Größe. Kommazahlen sind SINGLE, bei mehr als 7 Ziffern DOUBLE. Nullen nach dem Komma und die Ziffern des Exponenten zählen mit: `.01234567` und `1.17549E-38` sind DOUBLE, `1.5E-5` ist SINGLE. `&H` und `&O` gehen nur bis 16 Bit, `&HFFFF` ist -1, größere Werte ergeben beim Laden einen Überlauf.

## Rechnen
- Ganzzahlen laufen bei `+`, `-`, `*` nicht über. Passt das Ergebnis nicht, wird es größer: `i%+1` mit 32767 ergibt 32768, `i%*i%` ergibt `1.073676E+09` (SINGLE), LONG wird DOUBLE.
- `SQR(100000)` ist SINGLE: Mathematische Funktionen liefern nur für DOUBLE einen DOUBLE.
- `/` mit INTEGER und SINGLE ergibt SINGLE, mit LONG oder DOUBLE ergibt DOUBLE: `100/3` hat 7 Stellen, `1000000/3` hat 16.
- `\` und `MOD` runden erst die Operanden (`7.5\2` = 4). `\` schneidet ab, `MOD` hat das Vorzeichen des ersten Operanden. `100000\3` geht, `100000 MOD 7` ergibt Fehler 6.
- `AND` usw. runden auf Ganzzahl, bis 32 Bit (`100000 AND 65535` = 34464). `NOT` geht nur bis 16 Bit, `NOT 100000` ergibt Fehler 6.
- Vergleiche ergeben -1 oder 0. `.1=.1#` ist falsch.
- `-2^2` = -4, `0^0` = 1, `(-2)^3` = -8.

## Runden
`CINT`, `CLNG` und `\` runden die Hälfte zur geraden Zahl: 0.5 wird 0, 1.5 wird 2, 2.5 wird 2. `k%=32767.5` ergibt Fehler 6. `PRINT USING` rundet die Hälfte meist von der Null weg: 0.5 wird 1, 2.5 wird 3, aber `.005` mit `##.##` ergibt `0.00` und `-3.145` mit `###.##` ergibt `-3.14`.

## Fehler
| Nummer | Wann |
|---|---|
| 5 | `SQR(-1)`, `LOG(0)`, `LOG(-1)`, `(-2)^.5`, `SIN` und `COS` ab 8192π (SINGLE) und ab 2^27 (DOUBLE), `TAN` ab der Hälfte davon |
| 6 | Überlauf, auch bei Kommazahlen (`1E38*10`, `EXP(89)`) und `VAL("1E400")` |
| 11 | jede Division durch 0, auch `0/0` und `0^-1` |

Zu kleine Ergebnisse werden ohne Fehler 0. Kleinste Zahlen: `1.175494E-38` (SINGLE) und `2.225073858507201D-308` (DOUBLE).

## Ausgabe
- `PRINT` schreibt ein Leerzeichen oder `-` vor die Zahl und ein Leerzeichen dahinter. `STR$` lässt das hintere weg.
- Keine führende Null: `.25`, `-.1`.
- Exponent mit Vorzeichen und mindestens 2 Stellen: `1E+07`, `1E-10`, `1D+16`, `3.333333333333334D-03`.
- Exponentenschreibweise, sobald die Ziffern mit allen Nullen nicht mehr in 7 bzw. 16 Stellen passen.
- `HEX$` und `OCT$`: INTEGER mit 16 Bit (`HEX$(-1)` = `FFFF`), größere Werte mit 32 Bit. `HEX$(-32768)` ergibt `FFFF8000`.
- `VAL` überspringt Leerzeichen (`"1 2"` ergibt 12) und hört beim ersten unpassenden Zeichen auf.
- `USING`: zu breite Zahlen mit `%` davor, `0` vor dem Komma nur bei Platz in der Maske.

## Zufallszahlen
Aus den Ausgaben bestimmt: 24 Bit, `neu = alt * 214013 + 2531011`, Anfangswert `4FC752` (hexadezimal), Ergebnis geteilt durch 2^24 als DOUBLE. `RANDOMIZE n` ersetzt nur die unteren 16 Bit. `RND(-n)` setzt den Wert neu, `RND(0)` wiederholt die letzte Zahl. Beide Argumente werden auf INTEGER gerundet, darüber Fehler 6.

## Auffällig
- `USING` mit mehr als 24 `#` ergibt Fehler 5.
- Eines der Argumente von `VAL("&O777777")`, `VAL("&H12345")` oder `CVI("AB")` beendet das Original oder stürzt ab. Bei uns gibt es Fehler 6 oder das Ergebnis.
- Nach dem Fehler in `VAL("1E400")` mit `RESUME NEXT` meldete eine fehlerfreie `PRINT`-Zeile Fehler 2. Einmal beobachtet, Ursache unbekannt. Wird nicht nachgebaut.
- ACE 3.0.1 gibt `1/4` als `0.25` aus, AmigaBASIC als `.25`.

## Nicht gemessen
- Genauigkeit der Funktionen in der Breite. Gemessen wurde je ein Wert: `SIN(1)` ergibt `.841471`.
- Verhalten auf einem 68040 oder mit FPU
