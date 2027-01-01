# Status

Stand: 1. Januar 2027 · Meilenstein M0 (Umgebung), Zweig `m0-environment`

## Erledigt
- `make` baut `build/MUIBasic5` unter Windows (`cmd.exe`, `C:\amiga-gcc`, gcc 16.2.0b) ohne Warnungen.
- `tools/run-uae.ps1` startet WinUAE mit eigener Konfiguration und einer Kopie des Testsystems, führt ein AmigaDOS-Skript aus und holt Ausgabe und Screenshots nach `build/emu/<Name>/`.
- MUI-Fenster erscheint auf dem Screenshot und endet mit Ctrl-C (`tests/emu/muiwindow.script`).
- Beide Icons erscheinen auf OS 3.2.3 farbig und mit Schatten (`tests/emu/icons.script`, von Hand am Screenshot geprüft).

## Beobachtungen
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
ACE 3.0.1 aus dem Quellcode bauen und die ACE-Testreihe (`verify/tests`) als Ausgangswert festhalten. Makefiles, Testreihe und Submodule fehlen in `ace-basic.lha` und stehen nur im Git-Repo (Tag 3.0.1).

## Nicht getestet
- `run-uae.ps1` mit eingebautem Ausgabevergleich als Ganzes. Der Vergleich (`tools/compare-output.ps1`) wurde mit den Ausgaben des ACE-Laufs geprüft, auch der Fehlerfall.
- 68000-Code auf einem emulierten 68000
- `Makefile` und `tools/setup-env.sh` unter Linux
- `tools/run-uae.sh` (FS-UAE) gibt es noch nicht

## Offene Fragen
- WinUAE-Fenster am 1.1.2027: 12 von 15 hat das Testskript selbst hart beendet, 3 endeten früh mit Exitcode 0 (Michael hat einige Fenster geschlossen). Kein Absturz in Ereignisanzeige, WER oder WinUAE-Ordner nachweisbar. Ein weiterer Lauf mit normalem Schließen verlief ohne Auffälligkeit.
- Im Testsystem ist TextEditor.mcc 15.55 installiert. `MUIM_TextEditor_TestPos` gibt es laut Projektbeschreibung erst ab 15.56.
- Laufzeit-Ausnahme von David Benn und Manfred Bergmann (vor der ersten Veröffentlichung).
