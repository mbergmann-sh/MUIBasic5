# Dateiformat tokenisierter AmigaBASIC-Programme

Bestimmt am 1.1.2027 allein aus Dateivergleichen: Programme, die das Original mit `SAVE "x"` und mit `SAVE "x",A` gespeichert hat (`tests/amigabasic/*.bas`, Ergebnisse in `tests/amigabasic/original/`). Das AmigaBASIC-Programm wurde nur ausgeführt, nie untersucht. Umsetzung als Prototyp: `tests/amigabasic/tokfile.py`, dort steht auch die vollständige Tokentabelle. Alle Zahlen sind Big Endian.

## Datei
| Teil | Inhalt |
|---|---|
| Kennung | 1 Byte `F5`. Andere Dateien sind ASCII. |
| Zeilen | siehe unten |
| Ende | 3 Nullbytes. Ist der nächste Offset gerade, folgt ein Füllbyte mit beliebigem Wert. |
| Namen | bis zum Dateiende: Längenbyte, dann der Name ohne Typzeichen. Der erste hat die Nummer 0. |

## Zeile
| Bytes | Inhalt |
|---|---|
| 2 | Länge der ganzen Zeile. Bit 15 gesetzt: Die Zeile hat eine Zeilennummer. |
| 1 | Anzahl der Leerzeichen am Anfang (hinter der Zeilennummer) |
| 2 | Zeilennummer, nur wenn Bit 15 gesetzt ist |
| n | Tokens |
| 1 | `00` |

## Tokens
| Code | Bedeutung |
|---|---|
| `01 nnnn` | Variable, Funktion oder SUB mit Namensnummer. Ein Typzeichen folgt als ASCII. |
| `02 nnnn` | Sprungmarke am Zeilenanfang, `:` folgt als ASCII |
| `03 00 nnnn` | Verweis auf eine Sprungmarke |
| `08 xxxxxx` | nach `THEN`, `ELSE`, `ELSEIF` im Block-IF: interner Wert, beim Lesen überspringen |
| `0B nnnn` / `0C nnnn` | oktale / hexadezimale Konstante |
| `0E nnnnnn` | Zeilennummer als Ziel |
| `0F nn` | Ganzzahl 10 bis 255 |
| `11` bis `1A` | Ziffer 0 bis 9 |
| `1C nnnn` | Ganzzahl, 16 Bit |
| `1D` + 4 Bytes | SINGLE (IEEE) |
| `1E` + 4 Bytes | LONG, mit `&` ausgeben |
| `1F` + 8 Bytes | DOUBLE (IEEE), mit `#` ausgeben |
| `20` bis `7E` | ASCII; `"` beginnt eine Zeichenkette bis zum nächsten `"` oder Zeilenende |
| `80` bis `F7` | Schlüsselwort oder Operator, 1 Byte |
| `F8` bis `FB` + 1 Byte | Schlüsselwort, 2 Bytes |

## Besonderheiten
- `'` steht als `3A AF E8` (`:REM'`), `ELSE` in einer IF-Zeile als `3A 8E`, `WHILE` als `BE EC`. Der Zusatz wird nicht ausgegeben.
- Nach `REM` und `'` folgt Text bis zum Zeilenende, nach `DATA` bis zum `:` außerhalb von Anführungszeichen.
- `<=`, `>=` und `<>` sind zwei einzelne Zeichen. Die Reihenfolge bleibt erhalten.
- Zwischen Zahl und Wort setzt das Listing ein Leerzeichen, auch wenn in der Datei keines steht.
- `?` wird zu `PRINT`, `GO TO` zu `GOTO`. Ein Tabulator wird zu einem Leerzeichen.
- Groß-/Kleinschreibung eines Namens: Es gilt überall die Schreibweise des ersten Auftretens.
- Zahlen: SINGLE mit 7, DOUBLE mit 16 Stellen. Exponentenschreibweise (`E`/`D`), wenn die Ziffern dafür nicht reichen. `!` nur bei SINGLE ohne Nachkommastellen und ohne Exponent.
- `SAVE "x",A` verliert in `REM`, `'` und `DATA` die Zeichen `F8`, `FA`, `FC`, `FE` (ø ú ü þ). In der tokenisierten Datei stehen sie noch. Unser Leser behält sie.

## Geprüft
- 7 eigene Programme (437 Zeilen): gleich wie der Text des Originals, bis auf 3 Zeilen mit den vier verlorenen Zeichen.
- 11 tokenisierte Beispiele der Extras-Diskette (2490 Zeilen): gleich. Dafür wurde jeder Datei eine erste Zeile hinzugefügt, die das Programm speichert (`tokfile.py resave`). AmigaBASIC hat alle so geänderten Dateien geladen.

## Offen
- Bedeutung des Werts nach `08`. Zum Lesen nicht nötig. Ob AmigaBASIC beliebige Werte annimmt, ist ungeprüft und zählt erst beim Schreiben von Block-IF.
- Geschützt gespeicherte Programme (`SAVE "x",P`): nicht untersucht.
