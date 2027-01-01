# Status

Stand: 1. Januar 2027 · Meilenstein M0 (Umgebung), Zweig `m0-environment`

## Erledigt
- `make` baut `build/MUIBasic5` unter Windows (`cmd.exe`, `C:\amiga-gcc`, gcc 16.2.0b) ohne Warnungen.
- `tools/run-uae.ps1` startet WinUAE mit eigener Konfiguration und einer Kopie des Testsystems, führt ein AmigaDOS-Skript aus und holt Ausgabe und Screenshots nach `build/emu/<Name>/`.
- MUI-Fenster erscheint auf dem Screenshot und endet mit Ctrl-C (`tests/emu/muiwindow.script`).
- Beide Icons erscheinen auf OS 3.2.3 farbig und mit Schatten (`tests/emu/icons.script`, von Hand am Screenshot geprüft).
- ACE 3.0.1, eigene Testreihe (`verify/tests`): Original 251 von 251 bestanden, Liste in `tests/ace/baseline-3.0.1.txt` (`tests/emu/ace-suite.script`).
- ACE-Compiler und 68020-Laufzeit aus dem Quellcode gebaut (`tools/build-ace.sh`). Ohne Bildschirm- und Gadget-Tests 202 von 202 bestanden, Ergebnisliste gleich wie beim Original (`tests/emu/ace-suite-built.script`).

## Beobachtungen
- Aussagekraft der ACE-Testreihe: 28 Fehlertests gelten auch dann als bestanden, wenn der Compiler gar nicht arbeitet. 12 Oberflächentests werden nur übersetzt. Nur 4 Tests vergleichen die Ausgabe mit einer Datei, die übrigen prüfen mit `ASSERT`.
- `C:/amiga-gcc/.../ndk-include/devices/timer.h` enthält anonyme Unions, die vbcc verwirft; Strukturen mit `timeval` werden dadurch falsch. Für vbcc die Header aus `NDK3.2/Include_H` nehmen.
- ACE läuft nicht unter vamos: `AllocRemember` (intuition.library) fehlt dort. ACE-Tests brauchen den Emulator.
- ACE 3.0.1 gibt `PRINT 1/4` als ` 0.25 ` aus. Mit AmigaBASIC vergleichen (M1, Punkt 4).

## Abnahme M0
| Punkt | Stand |
|---|---|
| MUI-Fenster mit gcc 16 auf Emulator-Screenshot | erfüllt |
| `make` auf Michaels Windows-Rechner | erfüllt |
| Icons farbig und mit Schatten | erfüllt |
| ACE-„Hallo“ gibt den erwarteten Text aus | erfüllt (ACE 3.0.1, 68020- und 68000-Code, beide auf dem 68040 ausgeführt) |

## Nächster Schritt
M0 nach Michaels Zustimmung nach `main` mergen. Danach M1, Punkt 1: Editor-Prototyp mit TextEditor.mcc.

## Nicht getestet
- 68000-Laufzeit von ACE aus dem Quellcode (nicht gebaut); Bildschirm- und Gadget-Tests mit dem eigenen Bau
- `run-uae.ps1` mit eingebautem Ausgabevergleich als Ganzes. Der Vergleich (`tools/compare-output.ps1`) wurde mit den Ausgaben des ACE-Laufs geprüft, auch der Fehlerfall.
- 68000-Code auf einem emulierten 68000
- `Makefile` und `tools/setup-env.sh` unter Linux
- `tools/run-uae.sh` (FS-UAE) gibt es noch nicht

## Offene Fragen
- WinUAE-Fenster am 1.1.2027: 12 von 15 hat das Testskript selbst hart beendet, 3 endeten früh mit Exitcode 0 (Michael hat einige Fenster geschlossen). Kein Absturz in Ereignisanzeige, WER oder WinUAE-Ordner nachweisbar. Ein weiterer Lauf mit normalem Schließen verlief ohne Auffälligkeit.
- Im Testsystem ist TextEditor.mcc 15.55 installiert. `MUIM_TextEditor_TestPos` gibt es laut Projektbeschreibung erst ab 15.56.
- Laufzeit-Ausnahme von David Benn und Manfred Bergmann (vor der ersten Veröffentlichung).
