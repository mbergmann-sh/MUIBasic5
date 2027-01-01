# MUIBasic5 – Projektplan

Version 0.1 · 1. Januar 2027

Jeder Meilenstein endet mit etwas, das läuft. Der nächste beginnt erst, wenn die Abnahme erfüllt ist. Reihenfolge nach Risiko: zuerst klären, was das Projekt kippen könnte.

## Vorbereitung durch Michael
- [ ] Claude-Projekt „MUIBasic5“ anlegen, `MUIBasic5_Projektanweisungen.md` in die Anweisungen kopieren
- [ ] Projektbeschreibung und Projektplan als Projektdateien hochladen
- [ ] GitHub-Repo `mbergmann-sh/MUIBasic5` anlegen, zunächst **privat**, und Claude Zugriff geben
- [ ] Prüfen, dass die Skills `mui-skills` und `amiga-guru` im Projekt verfügbar sind
- [ ] Testsystem bereitstellen (nur im Projekt, **nicht** im Repo):
  - Kickstart-ROM 3.2.x. Ohne ROM startet das Workbench-Abbild nicht.
  - Workbench 3.2.x als `.hdf`, damit Schutzbits und Dateinamen erhalten bleiben; MUI 5, TextEditor.mcc, BetterString.mcc und NList.mcc installiert. So klein wie möglich und gepackt.
  - Für Vergleichstests: Kickstart 1.3, Workbench 1.3 und die Extras-Diskette mit AmigaBASIC
- [ ] NDK 3.2 und MUI-5-SDK bereitstellen, falls die Kopien aus `amiga-guru` nicht reichen
- [ ] 10 bis 20 AmigaBASIC-Programme sammeln, möglichst je einmal tokenisiert und als ASCII
- [x] David Benn und Manfred Bergmann wegen der Lizenz anschreiben (ACE steht jetzt unter Apache 2.0)

Ist das Abbild zu groß für das Projekt, liegt es in einem Ordner auf dem Rechner, den Claude über die Desktop-App lesen darf.

## M0 – Umgebung
- Repo-Gerüst, `STATUS.md`, `DECISIONS.md`, `PROVENANCE.md`, `.gitignore` mit `local/`
- `tools/setup-env.sh`: gcc 16, vasm, vlink, vamos, FS-UAE
- `Makefile` für Windows (`C:\amiga-gcc`) und Linux
- Icons für Programm und Schublade auf OS 3.2 prüfen
- Toolchain nach dem ersten Bau mit `make package` archivieren und wiederverwenden
- `tools/run-uae.sh`: startet FS-UAE ohne Bildschirm, führt ein Skript aus, holt Ausgaben und Screenshot ab
- ACE 3.0.1 im Emulator bauen lassen und dessen Testreihe als Ausgangswert festhalten

**Abnahme:** Ein MUI-Fenster, mit gcc 16 gebaut, erscheint auf einem Screenshot aus dem Emulator. Ein mit ACE übersetztes „Hallo“ gibt den erwarteten Text aus. `make` läuft auch auf Michaels Windows-Rechner. Beide Icons werden auf der Workbench farbig und mit Schatten angezeigt.

## M1 – Risiken klären
Vier kleine Prototypen, jeder mit Ergebnis in `DECISIONS.md`:
1. **Editor:** `MB5Editor` als Unterklasse von TextEditor.mcc mit 3000 Zeilen, Färben beim Tippen und mitrollenden Zeilennummern. Flüssig auf 68030/50?
2. **Referenz:** AmigaBASIC unter 1.3 automatisch starten und Ausgaben abholen
3. **Tokenformat:** Aufbau der `.bas`-Dateien allein aus Dateivergleichen bestimmen
4. **Zahlen:** Bereich, Genauigkeit, Rundung und Ausgabeformat von AmigaBASIC messen

**Abnahme:** Für jeden Punkt ist der Weg entschieden. Ist der Editor zu langsam: nur sichtbare Zeilen färben, dann Erweiterung bei amiga-mui vorschlagen, zuletzt Fork.

## M2 – Frontend
- Lexer und Parser mit drei Dialekten, Syntaxbaum, Typprüfung, Fehlermeldungen mit Zeile und Spalte
- Leser und Schreiber für tokenisierte Dateien
- `compat/matrix.csv` mit allen AmigaBASIC-Wörtern
- Kommandozeilenwerkzeug `mb5 --list datei.bas`

**Abnahme:** Alle gesammelten Programme werden gelesen. Tokenisiert und ASCII ergeben denselben Syntaxbaum. Gültige ACE-Tests werden angenommen, Fehlertests abgelehnt.

## M3 – VM und Laufzeitkern
- Zwischencode, Bytecode-VM, Direktmodus in der Shell
- Zahlen, Strings, Felder, `SUB STATIC`, `DATA`, `PRINT USING`, Dateien samt `FIELD`, `ON ERROR`/`RESUME`, `CHAIN`/`MERGE`

**Abnahme:** Textprogramme liefern dieselbe Ausgabe wie das Original. Jede Abweichung steht in der Matrix.

## M4 – Compiler
- Codegenerator für 68000 und 68020 ohne FPU, danach 68030/040/060 und FPU
- Startprüfung auf CPU und FPU
- Optimierer stufenweise, jede Stufe gegen `-O0` und die VM geprüft

**Abnahme:** VM und alle Compilerziele liefern gleiche Ergebnisse. Ein 68000-Programm läuft auf einem emulierten A500. Messwerte gegen ACE 3.0.1 liegen vor.

**→ Erster veröffentlichbarer Stand:** Kommandozeilen-Compiler. Lizenz: Apache 2.0.

## M5 – Amiga-Befehle
- `WINDOW`, `SCREEN`, `PALETTE`, Zeichenbefehle, `GET`/`PUT`, `PATTERN`
- `MENU`, `MOUSE`, `TIMER`, `BREAK`, `ON … GOSUB`
- `SOUND`, `WAVE`, `OBJECT.*`, `COLLISION`
- `LIBRARY` mit `.bmap`, `CALL` von Maschinencode
- Werkzeug „FD-Creator“: erzeugt wie `ConvertFD` aus FD-Dateien die `.bmap`-Dateien, für AmigaOS 1.3, 3.1 und 3.2

**Abnahme:** Grafikausgaben stimmen im Bildvergleich mit dem Original überein. Die Beispielprogramme der Extras-Diskette laufen oder ihre Abweichung ist begründet.

## M6 – IDE
- Aufbau und Menüs nach `GUI.md` (Vorgabe von Michael)
- Tokenisierte AmigaBASIC-Dateien im Editor öffnen und als ASCII speichern (Leser aus M2)
- MUI-Anwendung mit `MB5Editor` aus M1, Syntaxfarben, Projekten, Fehlerliste mit Sprung, Direktmodus, ARexx-Port, deutschem Katalog

**Abnahme:** Ein Programm lässt sich ohne Shell schreiben, übersetzen, korrigieren und starten. Automatischer Test über ARexx. Nach 50 Start/Ende-Zyklen kein Speicherverlust.

## M7 – Debugger
- Haltepunkte, Einzelschritt, Variablenanzeige, Aufrufliste, Trace auf der VM

**Abnahme:** Ein vorbereiteter Fehler wird in der IDE nur mit dem Debugger gefunden. Die IDE bleibt dabei bedienbar.

## M8 – GUI-Builder (MUI)
- Objektmodell, `.mbgui`, Baum, Eigenschaften, Vorschau, Codeausgabe, Menü-Editor

**Abnahme:** Ein Programm mit zwei Fenstern, Liste und Menü entsteht vollständig im Builder. Erneutes Erzeugen lässt eigenen Code unverändert.

## M9 – Version 1.0
- Handbuch (AmigaGuide, deutsch und englisch), Beispiele, Installer, Aminet-Paket
- Betatest auf echter Hardware: 68000, 68030, 68060 und Pi 400

**Abnahme:** Installation und erstes Programm gelingen auf einem frischen AmigaOS 3.2 nach Anleitung. **Alle Befehle von AmigaBASIC und alle Befehle von ACE laufen, im Interpreter und im Compiler** (Vorgabe von Michael, 1.1.2027). Nachweis ist `compat/matrix.csv`: kein Wort steht mehr auf `open` oder `untested`. Michael prüft zusätzlich mit den Programmen aus zwei AmigaBASIC-Büchern.

## Danach
In dieser Reihenfolge (Vorgabe von Michael, 1.1.2027):
1. **Umwandler für alte QuickBasic- und QBasic-Programme** in MUIBasic5-Programme. Er kommt vor den weiteren GUI-Buildern. Lässt sich ein Bildschirmmodus nicht eindeutig übertragen, fragt ein Screenmode-Requester nach. Unterlagen und Beispielprogramme liegen in `local/qbasic` (nicht im Repo); Prüfprogramm ist `SORTDEMO.BAS`, als Vorlage dient Michaels Bild mit den Balken.
2. ReAction-Ausgabe und GadTools-Ausgabe des GUI-Builders.
3. Debugger für kompilierte Programme und weitere Punkte aus Abschnitt 9 der Projektbeschreibung.

## Risiken
| Risiko | Folge | Gegenmaßnahme |
|---|---|---|
| ACE-Teile unter anderer Lizenz übernommen | Lizenzkonflikt | nur den Apache-Stand verwenden; Herkunft in `PROVENANCE.md` |
| Syntaxfarben zu langsam | zähes Tippen | Prototyp in M1, Ausweichwege in Abschnitt 6.1 der Projektbeschreibung |
| Tokenformat unvollständig | alte Programme nicht lesbar | ASCII funktioniert immer; Format an vielen Dateien prüfen |
| Optimierer erzeugt falschen Code | schwer findbare Fehler | VM als Vergleich, jede Stufe abschaltbar |
| Emulator weicht von Hardware ab | Fehler erst spät sichtbar | ab M4 Tests auf echten Geräten |
| Umfang wächst | nichts wird fertig | neue Ideen nur in die Erweiterungsliste |

## Erste Nachricht im neuen Projekt
> Starte mit M0. Lies Projektbeschreibung und Projektplan, richte die Umgebung ein und lege das Repo-Gerüst an. Nenne mir zuerst alles, was dir von der Vorbereitungsliste noch fehlt.
