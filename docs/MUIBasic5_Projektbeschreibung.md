# MUIBasic5 – Projektbeschreibung

Version 0.1 · 1. Januar 2027 · Michael Bergmann

**Kurzfassung für das Projektfeld:** MUIBasic5 ist ein zu AmigaBASIC kompatibles BASIC-System für AmigaOS 3.2. Es verbindet die Sprache von AmigaBASIC mit den Erweiterungen von ACE BASIC, einen optimierenden Compiler für 68000 bis 68060 und eine MUI-5-IDE mit Editor, Debugger und GUI-Builder.

## 1. Ziele
| Nr. | Ziel |
|---|---|
| Z1 | AmigaBASIC-Programme laufen unverändert, soweit sie nicht von Interna des alten Interpreters abhängen (Abschnitt 4) |
| Z2 | Alle Fähigkeiten von ACE 3.x bleiben nutzbar |
| Z3 | Direktmodus und Compiler liefern dieselben Ergebnisse |
| Z4 | Der Compiler erzeugt eigenständige Programme für 68000, 68020, 68030, 68040 und 68060, mit und ohne FPU |
| Z5 | Alles ist aus einer MUI-Oberfläche bedienbar: schreiben, starten, Fehler finden, Oberfläche entwerfen |
| Z6 | Der GUI-Builder ist so gebaut, dass später ReAction als zweites Ziel dazukommen kann |
| Z7 | Version 1.0 unterstützt alle Befehle von AmigaBASIC und alle Befehle von ACE, im Interpreter und im Compiler (Vorgabe von Michael, 1.1.2027) |

**Vorerst nicht geplant:** AmigaOS 4, MorphOS, AROS, PowerPC, IDE unter AmigaOS 1.3/2.x.

## 2. Plattform
| | IDE und Compiler | Erzeugte Programme |
|---|---|---|
| CPU | 68020+ | je nach Ziel ab 68000 |
| System | AmigaOS 3.2, MUI 5 | AmigaOS 2.0+ (wie ACE 3.x); mit MUI-Oberfläche: MUI nötig |
| Zusätze | TextEditor.mcc, BetterString.mcc, NList.mcc; TheBar.mcc wahlweise | keine, außer vom Programm genutzt |

### Entwicklungsrechner
| | Michael (Windows) | Claude (Linux) |
|---|---|---|
| Toolchain | `C:\amiga-gcc` | `/opt/amiga` |
| Test | WinUAE, Pi 400 | vamos, FS-UAE |

Ein gemeinsames `Makefile` erkennt das System. Abweichende Pfade stehen in `local.mk` (nicht im Repo).

## 3. Aufbau
```
 .bas (tokenisiert/ASCII) · .b (ACE)
              |
        Lexer + Parser  (Dialekt: AMIGABASIC | ACE | MB5)
              |
        Syntaxbaum -> Typprüfung -> Zwischencode (IR)
              |                          |
      Bytecode-VM                 Optimierer -> 68k-Codegenerator
 (Direktmodus, Debugger)                 |
              |                     vasm -> vlink -> Programm
              +---- gemeinsame Laufzeitbibliothek ----+
```
Der Direktmodus braucht einen Interpreter. Deshalb führt eine VM denselben Zwischencode aus, den auch der Compiler verwendet.

ACE schreibt seinen Assembler heute direkt beim Parsen heraus. Für Interpreter, Debugger und weitergehende Optimierung ist ein Syntaxbaum nötig. Übernommen werden Laufzeitbibliothek, Schlüsselwörter, bewährte Codemuster, Submodule und Tests. Parser und Codegenerator werden neu aufgebaut. ACE 3.0.1 bleibt als Vergleichscompiler im Test.

### Verzeichnisse
```
core/       Lexer, Parser, IR, Optimierer, VM, Codegenerator (portabel)
runtime/    Laufzeitbibliothek (C und 68k-Assembler)
ide/        MUI-Anwendung
guibuilder/ Objektmodell, MUI-Ausgabe, später ReAction
compat/     Kompatibilitätsmatrix, Testprogramme, Referenzausgaben
tests/      Unit-, Compiler- und Emulatortests
tools/      Setup, Testlauf, Hilfswerkzeuge
docs/       STATUS, DECISIONS, PROVENANCE, Handbuch
third_party/ace/  unveränderter ACE-Stand als Referenz
local/      ROMs, Workbench, SDKs (nicht im Repo)
```

## 4. Sprache und Kompatibilität
### Dialekte
ACE und AmigaBASIC widersprechen sich an mehreren Stellen. Ein gemeinsamer Modus kann deshalb nicht beiden gerecht werden:

| Thema | AmigaBASIC | ACE |
|---|---|---|
| Unterprogramme | `SUB … STATIC` | ohne `STATIC`, Variablen nicht statisch, Rekursion erlaubt |
| Aufruf ohne `CALL` | Parameter ohne Klammern | Klammern Pflicht |
| Direktzugriffsdateien | `FIELD`, `LSET`, `MKx$`, `CVx` | Strukturen |
| Gleitkommaformat in Dateien | laut ACE-Dokumentation Microsoft-Format | IEEE 754 |

- `AMIGABASIC`: Standard für tokenisierte Dateien. Nur die alten Schlüsselwörter sind reserviert.
- `ACE`: Standard für `.b`-Dateien.
- `MB5`: Standard für neue Programme. AmigaBASIC-Kern plus ACE-Erweiterungen; Konflikte werden einzeln in `docs/DECISIONS.md` entschieden.

Umschaltbar in der IDE und per `OPTION DIALECT`.

### Was ACE zu AmigaBASIC fehlt
Von den 198 AmigaBASIC-Wörtern, die ACE reserviert, tauchen rund 50 im Compiler nirgends mehr auf (Textsuche, Stand 3.0.1, im Einzelnen noch zu prüfen):

- **Dateien:** `FIELD LSET RSET CVI CVL CVS CVD MKI$ MKL$ MKS$ MKD$`
- **Grafikobjekte:** alle `OBJECT.*`, `COLLISION`
- **Fehlerbehandlung:** `RESUME`, `ERL`
- **Felder:** `ERASE`, `LBOUND`, `UBOUND`, `OPTION BASE`
- **Ausgabe:** `PRINT USING`, `WIDTH`, `LPRINT`, `LPOS`, `PRESET`
- **Programmsteuerung:** `CHAIN`, `MERGE`, `RUN`, `CONT`
- **Direktmodus:** `LIST`, `LLIST`, `LOAD`, `SAVE`, `NEW`, `DELETE`
- **Typen:** echtes `DOUBLE` in der Sprache (ACE: bisher nur als Submodul), `CDBL`

Dazu kommen das Lesen tokenisierter Dateien und Abweichungen bei vorhandenen Befehlen, etwa beim Runden. Alle Wörter stehen in `compat/matrix.csv` mit Status, Test und Beleg.

### Grenzen
Diese Fälle werden erkannt und gemeldet, aber nicht nachgebildet:
- `PEEK`/`POKE` auf interne Strukturen des alten Interpreters
- Programme, die auf die Geschwindigkeit eines 7-MHz-68000 angewiesen sind
- `SAY`/`TRANSLATE$` ohne vorhandene `narrator.device` und `translator.library`
- Maschinencode in Feldern, der auf neueren CPUs nicht läuft

## 5. Compiler
| Option | Werte |
|---|---|
| CPU | 68000, 68020, 68030, 68040, 68060, `68020-060` (gemeinsame Teilmenge) |
| FPU | keine, 68881/68882, 68040 intern, 68060 intern |
| Optimierung | `-O0` (Debug), `-O1`, `-O2`, `-Os` |
| Prüfungen | Feldgrenzen, Überlauf, Stack, Abbruch mit Ctrl-C |
| Debug-Info | Zeilentabelle, Variablen |

Optimierungen: Konstantenfaltung und -weitergabe, toter Code, gemeinsame Teilausdrücke, Schleifeninvarianten, Registervergabe, Ganzzahl statt Gleitkomma wo beweisbar gleich, Peephole je CPU, Befehlsanordnung für den 68060. Jede ist einzeln abschaltbar. Ergebnisse müssen mit `-O0` übereinstimmen.

- Varianten ohne interne FPU (LC040, EC040, LC060, EC060) verwenden „keine“.
- Ein Programm prüft beim Start CPU und FPU und beendet sich mit einer Meldung, wenn sie nicht passen.

## 6. IDE (MUI 5)
- **Editor:** auf Basis von TextEditor.mcc, siehe 6.1. Mehrere Dateien als Register, Zeilennummern, Suchen/Ersetzen, Lesezeichen, SUB-/Label-Liste
- **Tokenisierte Programme:** Der Editor öffnet tokenisierte AmigaBASIC-Dateien direkt, wandelt sie in lesbaren Text um und kann sie als ASCII-Datei speichern. Er nutzt dafür den Leser aus `core/`, denselben wie der Compiler.
- **Eingabefelder:** BetterString.mcc
- **Fehlerliste:** Doppelklick springt zu Datei, Zeile und Spalte
- **Ausgabefenster** für Compiler und Direktmodus
- **Projekte:** Dateien, Ziel-CPU, FPU, Optionen, Icon, Version
- **Debugger:** Haltepunkte, Einzelschritt, Variablen, Aufrufliste, Trace (`TRON`/`TROFF`). Zuerst auf der VM, später für kompilierte Programme.
- **ARexx-Port**, damit die IDE fernsteuerbar und automatisch testbar ist
- **Hilfe** zum Wort unter dem Cursor (AmigaGuide)

Compiler und VM laufen in eigenen Prozessen. Die Oberfläche bleibt bedienbar, ein abgestürztes BASIC-Programm soll die IDE möglichst nicht mitreißen (ohne Speicherschutz nicht garantierbar).

### 6.1 Editor auf Basis von TextEditor.mcc
Quelle: https://github.com/amiga-mui/texteditor (LGPL 2.1, geprüfter Stand: April 2022, nach 15.56). Der Editor wird eine eigene Unterklasse, `MB5Editor`, mit `TextEditor.mcc` als Superklasse. Die Originalklasse bleibt unverändert und wird als normale MCC vorausgesetzt.

| Bereits vorhanden | Ergänzt `MB5Editor` |
|---|---|
| Cursor, Markieren, Zwischenablage, mehrstufiges Undo/Redo | Syntaxfarben je Dialekt |
| Suchen und Ersetzen (`MUIM_TextEditor_Search`, `_Replace`) | Spalte für Zeilennummern, Haltepunkte und Fehlermarken |
| Farben je Textblock (`MUIM_TextEditor_SetBlock`) | Sprung zu Zeile und Spalte mit Hervorhebung |
| Lesezeichen, änderbare Tastenbelegung, ARexx-Befehle | automatische Einrückung, Groß-/Kleinschreibung der Schlüsselwörter |
| Mausposition zu Textstelle (`MUIM_TextEditor_TestPos`, ab 15.56) | Hilfe und Variablenwert zum Wort unter der Maus |

**Syntaxfarben.** Die Klasse speichert Farben je Zeile, erkennt aber keine Sprache. `MUIA_TextEditor_Keywords` meldet nur getippte Wörter und färbt nichts. Ablauf daher:
1. Geänderte Zeile holen und mit dem Lexer aus `core/` zerlegen. Ein zweiter Lexer nur für den Editor ist nicht erlaubt.
2. Zeile auf Standardfarbe setzen, dann je Token `SetBlock` mit `MUIF_TextEditor_SetBlock_Color`.
3. Beim Laden zuerst den sichtbaren Bereich färben, den Rest in kleinen Portionen.

Im Quellcode geprüft:
- Färben setzt `MUIA_TextEditor_HasChanged`, aber nicht `MUIA_TextEditor_ContentsChanged`. Für „Datei geändert“ und als Auslöser fürs Färben deshalb nur `ContentsChanged` verwenden.
- `SetBlock` legt keinen Undo-Schritt an.
- Programmdateien ohne Farben und Stile speichern: `MUIV_TextEditor_ExportHook_NoStyle`.
- Zeilennummern gibt es nicht. Sie brauchen ein eigenes Objekt neben dem Text, das mitrollt. Zeilenumbruch ausschalten (`MUIV_TextEditor_WrapMode_NoWrap`), damit eine Textzeile einer Bildschirmzeile entspricht.

**Falls die Unterklasse nicht reicht:** zuerst eine allgemein nützliche Erweiterung bei amiga-mui vorschlagen. Ein eigener Fork ist der letzte Ausweg, dann unter eigenem Klassennamen und mit offenem Quellcode gemäß LGPL.

### 6.2 Icons
- Zwei `.info`-Dateien im NewIcons-Stil: Programm (`MUIBasic5/MUIBasic5.info`) und Projektschublade (`MUIBasic5.info`), jeweils normal und ausgewählt. Dazu ein einfaches Planar-Bild für Systeme ohne NewIcons-Unterstützung.
- Gestaltung: Licht von links oben, dunkle Kontur, **kurzer Schatten** (2 Pixel nach rechts unten, einfarbig), goldene „5“ als Erkennungszeichen.
- Quelle ist `tools/make_icons.py`; die Icons werden nie von Hand geändert. Projekt- und BASIC-Dateien bekommen später Icons im selben Stil.

## 7. GUI-Builder
- Eigenes, werkzeugneutrales Objektmodell: Fenster, Gruppen, Elemente, Menüs, Ereignisse. Textformat `.mbgui`, gut versionierbar.
- **Ausgabe 1:** BASIC-Code mit MUI-Befehlen. Ausgangspunkt ist ACEs MUI-Submodul.
- **Ausgabe 2 (später):** ReAction. MUI-eigene Angaben liegen deshalb in einem getrennten Abschnitt.
- **Ausgabe 3 (später):** GadTools. Dort stehen die Elemente an festen Positionen, es gibt kein automatisches Layout. Das Objektmodell muss deshalb auch Position und Größe aufnehmen können.
- Ereignisse verweisen auf SUBs. Erneutes Erzeugen überschreibt keinen selbst geschriebenen Code.
- Vorschau im echten MUI-Fenster. Import von `.MUIB` (MUIBuilder) ist ein möglicher Ausbau.

## 8. Lizenz
- MUIBasic5 erscheint unter der **Apache-Lizenz 2.0** (`LICENSE`, `NOTICE`).
- Compiler und Laufzeit von ACE stehen seit dem 1.1.2027 mit David Benns Erlaubnis ebenfalls unter Apache 2.0 (Manfred Bergmanns Repo, ab Release 3.1.0). Übernommen wird nur dieser Stand, nicht 3.0.1 (GPL).
- Die Laufzeitbibliothek wird in jedes kompilierte Programm gelinkt. Nach unserem Verständnis macht Apache 2.0 den Programmen der Anwender keine Vorgaben zur Lizenz; eine Ausnahmeregelung ist nicht mehr nötig. Keine Rechtsberatung.
- Nicht übernommen werden ACE-Teile unter anderen Bedingungen: `utils/ab2ascii-1.3` und `examples/reqed` (GPL), `ilbm.library` (Freeware). Submodule mit eigener Lizenzdatei einzeln prüfen.
- Vor dem Mitliefern prüfen: vasm, vlink, MCCs, MUI.

## 9. Erweiterungen
Neue Ideen hier eintragen. Sie werden erst mit einem Meilenstein im Projektplan verbindlich.

| Idee | Nutzen | Abhängig von | Status |
|---|---|---|---|
| ReAction-Ausgabe | GUIs ohne MUI | GUI-Builder | vorgesehen |
| GadTools-Ausgabe (Wunsch von Michael, 1.1.2027) | GUIs ohne MUI ab AmigaOS 2.0; ACE kennt GadTools schon | GUI-Builder | vorgesehen |
| Debugger für kompilierte Programme | Fehler im echten Programm finden | Debug-Info | vorgesehen |
| Eigener Assembler/Linker-Ausgang | schneller, keine Fremdwerkzeuge | Codegenerator | Idee |
| `.MUIB`-Import | alte Oberflächen weiterverwenden | GUI-Builder | Idee |
| CubicIDE-Anbindung | vorhandene ACE-Dateien nutzen | Sprache stabil | Idee |
| Mitgeliefertes Werkzeug „FD-Creator“ (Wunsch von Michael, 1.1.2027): erzeugt wie `ConvertFD` aus FD-Dateien die `.bmap`-Dateien für `LIBRARY`, für AmigaOS 1.3, 3.1 und 3.2 | Systembibliotheken aus BASIC nutzen | `LIBRARY` (M5) | vorgesehen |
| Der GUI-Builder legt Oberflächen für MUI und ReAction als MUIBasic5-Quelltext ab (Wunsch von Michael, 1.1.2027) | Oberflächen ohne Handarbeit | GUI-Builder (M8), ReAction-Ausgabe | vorgesehen |
| | | | |
