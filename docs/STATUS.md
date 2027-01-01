# Status

Stand: 1. Januar 2027 · Meilenstein M0 (Umgebung), Zweig `m0-environment`

## Erledigt
- `make` baut `build/MUIBasic5` unter Windows (`cmd.exe`, `C:\amiga-gcc`, gcc 16.2.0b) ohne Warnungen.
- `tools/run-uae.ps1` startet WinUAE mit eigener Konfiguration und einer Kopie des Testsystems, führt ein AmigaDOS-Skript aus und holt Ausgabe und Screenshots nach `build/emu/<Name>/`.
- MUI-Fenster erscheint auf dem Screenshot und endet mit Ctrl-C (`tests/emu/muiwindow.script`).
- Beide Icons erscheinen auf OS 3.2.3 farbig und mit Schatten (`tests/emu/icons.script`, von Hand am Screenshot geprüft).

## Abnahme M0
| Punkt | Stand |
|---|---|
| MUI-Fenster mit gcc 16 auf Emulator-Screenshot | erfüllt |
| `make` auf Michaels Windows-Rechner | erfüllt |
| Icons farbig und mit Schatten | erfüllt |
| ACE-„Hallo“ gibt den erwarteten Text aus | offen |

## Nächster Schritt
ACE 3.0.1 holen, im Emulator bauen, „Hallo“ übersetzen, Testreihe als Ausgangswert festhalten.

## Nicht getestet
- `tools/run-uae.ps1` nach dem Ausbau der Wiederholung (nur Syntax geprüft)
- `Makefile` und `tools/setup-env.sh` unter Linux
- `tools/run-uae.sh` (FS-UAE) gibt es noch nicht

## Offene Fragen
- Bei 3 von 15 Starts am 1.1.2027 endete WinUAE nach wenigen Sekunden mit Exitcode 0. Vermutlich hat Michael das Fenster geschlossen; Antwort steht aus.
- Im Testsystem ist TextEditor.mcc 15.55 installiert. `MUIM_TextEditor_TestPos` gibt es laut Projektbeschreibung erst ab 15.56.
- Laufzeit-Ausnahme von David Benn und Manfred Bergmann (vor der ersten Veröffentlichung).
