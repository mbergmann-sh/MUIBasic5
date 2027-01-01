# Status

Stand: 1. Januar 2027 · M0 bis M3 sind in `main`. M4 (Compiler) läuft auf Zweig `m4-compiler`.

## M4: Compiler
- `mb5 [--cpu 68000|68020|68030|68040|68060] [--fpu] --compile DATEI ZIEL` schreibt ein Programm für den Amiga. `make mb5 runtime` baut das Werkzeug und die Laufzeitdateien `mb5rt.*`.
- `-O1` (Voreinstellung): Ganzzahlen, Vergleiche, Schleifen und eindimensionale Ganzzahlfelder als direkter 68k-Code. `-O2` ist noch wie `-O1`.
- Messwerte, emulierter 68030/50 mit 68882, OS 3.2, 20 Runden in Sekunden (`tests/emu/bench.script`; `TIMER` zählt bei uns nur ganze Sekunden):

| | Interpreter (hochgerechnet aus 1 Runde) | 68000 `-O1` | 68020 `-O1` | 68020 FPU `-O1` | ACE 3.0.1 |
|---|---|---|---|---|---|
| Zählschleife | 120 | 0 | 1 | 1 | 0,8 |
| Sieb | 200 | 2 | 1 | 1 | 4,2 |
| SINGLE | etwa 20 | 6 | 6 | 5 | 0,6 |
| `SIN`, `SQR` | unter 20 | 4 | 4 | 1 | 0,1 |
| Text | etwa 20 | 5 | 5 | 4 | 0,4 |
- vamos (`tests/run/compiled.py`): 16 Programme für 68000 und 68020, `-O0` und `-O1`, 64 Läufe, 0 falsch. vamos kann keine FPU.
- WinUAE (A4000, 68040, OS 3.2; `tests/emu/compiled.script`): 15 Programme auf 4 Zielen (68000, 68020, 68020 mit FPU, 68040 mit FPU), 60 Läufe mit `-O0`, 0 falsch. Der Compiler lief dort auch selbst. Auf dem emulierten 68030/50 mit 68882: 16 Programme auf 3 Zielen mit `-O1`, 48 Läufe, 0 falsch. 68040 mit FPU und `-O1` ist noch nicht gelaufen.
- Startprüfung: 68020-Programm auf dem 68000 (vamos) und 68060-Programm auf dem 68040 (WinUAE) enden mit Meldung und Code 20. Die Meldung beim Start von der Workbench ist nicht getestet.
- Eigene mathematische Funktionen (`core/src/mb5_math.c`), größter Fehler 0,88 Einheiten der letzten Stelle (`tests/core/test_math.c`).
- `tests/run/instructions.py`: keine emulierten FPU-Befehle in den Laufzeitdateien für 68040 und 68060.
- Nicht getestet: 68060, emulierter A500, echte Hardware, `CHAIN` in kompilierten Programmen.
- Nächster Schritt: SINGLE und DOUBLE direkt rechnen, dann Text, dann der Lauf auf einem emulierten A500. Danach Präprozessor von ACE und `CHAIN` (vorläufig so entschieden, Michael kann es ändern). Die Spalte `compiler` der Matrix ist noch nicht gefüllt.
- Offene Fragen an Michael: Präprozessor von ACE (`#include`, `#define`); was `RUN "datei"` und `CHAIN` in kompilierten Programmen tun sollen (jetzt Fehler 73); `RANDOMIZE` ohne Wert nimmt die Uhr, das Original fragt nach einer Zahl.
- Lauffähige Zwischenstände liegen in `local/Workbench/MUIBasic-Dev` (nicht im Repo).

## M3: Interpreter
- `mb5 --run DATEI` führt ein Programm aus, `mb5` allein startet den Direktmodus, `mb5 --code` zeigt den Zwischencode.
- `wsl make test-host`: Vergleich mit dem Original: 16 Programme, 654 Ausgabezeilen, 13 absichtlich anders, 0 falsch; Direktmodus 14 Abläufe, 0 falsch. Die Tests aus M2 bestehen weiter.
- Im Emulator (A4000, 68040, OS 3.2; `tests/emu/interpreter.script`): 16 von 17 Programmen geben dasselbe aus wie auf dem PC. In `format` war die letzte Ziffer von `LOG(10#)` anders; seit den eigenen Funktionen aus M4 ist sie gleich. Cursor, `FILES` und `INKEY$` im Shell-Fenster am Screenshot und an der Ausgabe geprüft. Unter vamos ist alles gleich.
- Nicht dabei, kommt in M5: Grafik, Ton, Menüs, `PEEK`/`POKE`, `LIBRARY`, Ereignisse. Solche Befehle beenden das Programm mit „not available yet“.
- Matrix, Interpreter: 131 Wörter mit dem Original verglichen, 11 selbst getestet, 3 ungetestet (`BEEP`, `COLOR`, `SLEEP`), 138 offen.

## Abnahme M3
| Punkt | Stand |
|---|---|
| Textprogramme liefern dieselbe Ausgabe wie das Original | erfüllt für die eigenen Testprogramme. Programme aus den Büchern stehen noch aus. |
| Jede Abweichung ist dokumentiert | erfüllt, in `tests/run/compare.py` und `DECISIONS.md` |

## M2: Frontend
- `core/`: Lexer, Parser, Prüfung (Typen, Namen, Sprungmarken), Leser und Schreiber für tokenisierte Dateien, Zahlen. Drei Dialekte: `AMIGABASIC`, `ACE`, `MB5`.
- `mb5 --list | --check | --tree | --tok` (`make mb5`). Unter vamos dieselbe Ausgabe wie auf dem PC: `--tree` 46 von 46 Dateien, `--tok` 22 von 22.
- `wsl make test-host`: Lexer 599, Tokens 66, Schreiber 7, Parser 117 bestanden, 0 fehlgeschlagen. Vergleich mit dem Original: 412 Schreibweisen gleich, 8 absichtlich anders, 1 nicht messbar.
- `compat/matrix.csv`: 283 Wörter.

## Abnahme M2
| Punkt | Stand |
|---|---|
| Alle gesammelten Programme werden gelesen | 10 von 11 Beispielen ohne Meldung. `SaveILBM` wird wegen Zeile 159 abgelehnt; die Zeile ist auch im Original ein Syntaxfehler. |
| Tokenisiert und ASCII ergeben denselben Baum | erfüllt, alle Paare in `make test-host` |
| Gültige ACE-Tests angenommen | erfüllt, 223 von 223 (`tests/core/corpus.sh`) |
| ACE-Fehlertests abgelehnt | erfüllt, 28 von 28 |

Zusätzlich gelesen: 275 von 294 ACE-Beispielen und Hilfsprogrammen. Gründe für die übrigen 19: Präprozessor von ACE, neue reservierte Wörter (`CLASS`, `LTRIM$`), `SETXY`, Schreibfehler in alten Programmen.

## M1, Punkt 1: Editor
- `core/`: Lexer für eine Zeile mit Test (`make test-host`, unter Windows `wsl make test-host`): 423 bestanden, 0 fehlgeschlagen.
- `ide/src/mb5editor.c`: `MB5Editor` (Syntaxfarben) und `MB5LineNumbers`. Noch nicht ins Hauptprogramm eingebaut.
- `make editbench` baut das Testprogramm, `tests/emu/editbench.script` prüft Anzeige, Öffnen und Schließen, Tippen, Scrollen und Einfügen. 68040 und emulierter 68030/50: durchgelaufen, 0 Fehler.
- Färben läuft in der Tipppause. Auf dem 68030/50 flüssig, aber nur mit zwei Änderungen an TextEditor.mcc, die bisher nur lokal existieren (siehe `DECISIONS.md`). Vergleich der Fassungen: `tests/emu/editspeed.script`.
- Behoben: Die Zeilennummern richten sich nach dem Textbereich des Editors. Mit einer selbst gebauten TextEditor.mcc standen sie 5 Pixel tiefer. `editbench BENCH` vergleicht jetzt die Pixel. Auf dem 68040 mit allen drei Fassungen der Klasse bestanden.
- Nicht geklärt: In einem Lauf auf dem 68040 meldete `editbench` dreimal eine andere Zahl von Textänderungen als Tasten. Im nächsten Lauf trat das nicht mehr auf. Tritt es wieder auf, gibt das Programm die Anzahl und die betroffene Zeile aus.

## M1, Punkt 2 und 3: AmigaBASIC und Tokenformat
- `tools/run-amigabasic.ps1` startet AmigaBASIC unter Kickstart 1.3 und holt die Ausgaben nach `build/amigabasic/<Name>/`. 7 Läufe: 4 vollständig, 3 endeten an Fehlern in den Testprogrammen (korrigiert).
- Tokenformat bestimmt (`docs/TOKENFORMAT.md`), Prototyp `tests/amigabasic/tokfile.py`. Gleich wie das Original: 11 von 11 Beispielen (2490 Zeilen) und 7 von 7 eigenen Programmen; 3 Zeilen weichen absichtlich ab, weil das Original dort vier Zeichen verliert.
- Vorschlag an amiga-mui/texteditor: Entwurf in `local/texteditor-src/proposal-amiga-mui.txt`, nicht abgeschickt. Wartet auf Michael.

## M1, Punkt 4: Zahlen
- Rund 230 Ausdrücke im Original gemessen, Regeln in `docs/NUMBERS.md`, Vergleichswerte in `tests/amigabasic/original/`.

## Abnahme M1
Für alle vier Punkte ist der Weg entschieden (`DECISIONS.md`). Der Editor erreicht das Ziel auf dem 68030/50 nur mit den zwei Änderungen an TextEditor.mcc. Ob sie an amiga-mui gehen, entscheidet Michael.

## Erledigt in M0
- `make` baut `build/MUIBasic5` unter Windows (`cmd.exe`, `C:\amiga-gcc`, gcc 16.2.0b) ohne Warnungen.
- `tools/run-uae.ps1` startet WinUAE mit eigener Konfiguration und einer Kopie des Testsystems, führt ein AmigaDOS-Skript aus und holt Ausgabe und Screenshots nach `build/emu/<Name>/`.
- MUI-Fenster erscheint auf dem Screenshot und endet mit Ctrl-C (`tests/emu/muiwindow.script`).
- Beide Icons erscheinen auf OS 3.2.3 farbig und mit Schatten (`tests/emu/icons.script`, von Hand am Screenshot geprüft).
- ACE 3.0.1, eigene Testreihe (`verify/tests`): Original 251 von 251 bestanden, Liste in `tests/ace/baseline-3.0.1.txt` (`tests/emu/ace-suite.script`).
- ACE-Compiler und 68020-Laufzeit aus dem Quellcode gebaut (`tools/build-ace.sh`). Ohne Bildschirm- und Gadget-Tests 202 von 202 bestanden, Ergebnisliste gleich wie beim Original (`tests/emu/ace-suite-built.script`).

## Beobachtungen
- MUI 5: `MinMaxInfo` in `MUIM_AskMinMax` ist vor dem Aufruf der Superklasse 0. Erst danach lesen, sonst wird Adresse 4 (ExecBase) überschrieben.
- TextEditor.mcc meldet `MUIM_HandleEvent` nur an sich selbst (`ehn_Class`). Eine Unterklasse erfährt Änderungen über `OM_SET` mit `MUIA_TextEditor_ContentsChanged`. Die Zeilenzahl ist vor `MUIM_Show` 0.
- `Run >datei programm` fängt nur die Ausgabe von `Run`. Richtig: `Run >NIL: programm >datei`.
- `editbench` verliert je Öffnen und Schließen rund 1200 Bytes, auch mit reinem TextEditor.mcc ohne unsere Klassen. Ursache offen, vor M6 klären.
- Aussagekraft der ACE-Testreihe: 28 Fehlertests gelten auch dann als bestanden, wenn der Compiler gar nicht arbeitet. 12 Oberflächentests werden nur übersetzt. Nur 4 Tests vergleichen die Ausgabe mit einer Datei, die übrigen prüfen mit `ASSERT`.
- `C:/amiga-gcc/.../ndk-include/devices/timer.h` enthält anonyme Unions, die vbcc verwirft; Strukturen mit `timeval` werden dadurch falsch. Für vbcc die Header aus `NDK3.2/Include_H` nehmen.
- ACE läuft nicht unter vamos: `AllocRemember` (intuition.library) fehlt dort. ACE-Tests brauchen den Emulator.
- libnix: `printf("%.*s", 1, "0")` gibt nichts aus. Textstücke deshalb mit `fwrite` schreiben.
- AmigaBASIC-Läufe: Mit `-Alone` bleiben abgebrochene Programme im Speicher. Ab etwa 5 davon startet keines mehr, deshalb ein Kontrollprogramm ans Ende setzen.
- ACE 3.0.1 gibt `PRINT 1/4` als ` 0.25 ` aus, AmigaBASIC als ` .25 `.

## Abnahme M0
| Punkt | Stand |
|---|---|
| MUI-Fenster mit gcc 16 auf Emulator-Screenshot | erfüllt |
| `make` auf Michaels Windows-Rechner | erfüllt |
| Icons farbig und mit Schatten | erfüllt |
| ACE-„Hallo“ gibt den erwarteten Text aus | erfüllt (ACE 3.0.1, 68020- und 68000-Code, beide auf dem 68040 ausgeführt) |

## Nächster Schritt
Merge von `m3-vm` nach `main` nach Michaels Zustimmung. Danach M4 (Compiler).

## Nicht getestet
- Interpreter auf echter Hardware, auf dem 68000 und ohne FPU unter AmigaOS; Geschwindigkeit
- `LPRINT` und `LLIST` mit `PRT:`; `INKEY$` mit gedrückter Taste auf dem Amiga (auf dem PC geprüft)
- `MUIBasic5` nach der geänderten Linkzeile: übersetzt ohne Warnung, `tests/emu/muiwindow.script` noch nicht wiederholt
- `run-uae.ps1`, seit die Fensterfunktionen in `tools/uae-window.ps1` liegen (`run-amigabasic.ps1` benutzt sie erfolgreich)
- Editor auf echter Hardware, mit proportionaler Schrift, mit Zeilen über 1024 Zeichen und mit ESC-Zeichen im Text; Farben nach Rückgängig und nach Einfügen aus der Zwischenablage
- 68000-Laufzeit von ACE aus dem Quellcode (nicht gebaut); Bildschirm- und Gadget-Tests mit dem eigenen Bau
- `run-uae.ps1` mit eingebautem Ausgabevergleich als Ganzes. Der Vergleich (`tools/compare-output.ps1`) wurde mit den Ausgaben des ACE-Laufs geprüft, auch der Fehlerfall.
- 68000-Code auf einem emulierten 68000
- `Makefile` und `tools/setup-env.sh` unter Linux
- `tools/run-uae.sh` (FS-UAE) gibt es noch nicht

## Offene Fragen
- WinUAE-Fenster am 1.1.2027: 12 von 15 hat das Testskript selbst hart beendet, 3 endeten früh mit Exitcode 0 (Michael hat einige Fenster geschlossen). Kein Absturz in Ereignisanzeige, WER oder WinUAE-Ordner nachweisbar. Ein weiterer Lauf mit normalem Schließen verlief ohne Auffälligkeit.
- Im Testsystem ist TextEditor.mcc 15.55 installiert. `MUIM_TextEditor_TestPos` gibt es laut Projektbeschreibung erst ab 15.56.
- Präprozessor von ACE: unterstützen oder nicht (`DECISIONS.md`, M2).
- Vorschlag an amiga-mui/texteditor abschicken? Entwurf liegt bereit.
- Oberfläche der IDE: Vorgabe in `GUI.md`. Offen sind dort Tastenkürzel, Statusleiste und Toolbar.
