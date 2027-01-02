# Status

Stand: 2. Januar 2027 · Mit Michaels Zustimmung in `main`: M0 bis M7, der QBasic-Umwandler, die Wünsche zur Oberfläche und der Zweig `ace-words` mit allen ACE-Befehlen außer `ASSEM` und `EXTERNAL`, `SAYSAVE` und den Fassungen für 68040 bis 68060. Auf diesem Stand: `make test-host` ohne Fehler, `tests/run/compiled.py` 188 richtig, 0 falsch.

Mit Michaels Zustimmung in `main` (Zweig `help-key`): Die Help-Taste im Hauptfenster erklärt das markierte Schlüsselwort oder das am Cursor, im Emulator geprüft (`tests/emu/idehelp.script`, 5 Fälle) und von Michael ausprobiert. Reihenfolge nach Michaels Antwort vom 2.1.2027: danach M8 (MUI-GUI-Builder), dann `ASSEM` und `EXTERNAL` mit eigenem kleinen Assembler und eigenem Einbinden von Objektdateien.

Mit Michaels Zustimmung in `main` (Zweig `help-ok`): „OK“ unter der Erklärung eines Befehls, Verhalten in `GUI.md`, im Emulator geprüft (`tests/emu/idehelpok.script`, 4 Fälle). Dazu behoben: Seit „Gehe zu Zeile“ (29d6444) fehlte das Debuggerfenster; `tests/emu/idedebug.script` bestanden.

## M9: Handbuch (Zweig `manual`)
- Fertig: AmigaGuide-Handbuch auf Deutsch und Englisch, 25 Seiten und eine Seite je Befehl. Text: `ide/help/manual.*.txt`, erzeugt mit `python tools/make_guide.py`. Menü „Hilfe“, „Handbuch“ öffnet die Fassung in der Sprache der Oberfläche.
- PC: `tests/ide/check_guide.py` prüft Verweise, Zeilenlängen und die 18 Beispielprogramme, 0 falsch. Die Beispiele ohne Fenster liefen kompiliert in vamos.
- Emulierter 68040, OS 3.2 (`tests/emu/idemanual.script`): Öffnen aus der Oberfläche, fünf Seiten und die englische Fassung in MultiView auf Bildern geprüft, dazu das Beispiel mit Fenster und die Warteschleife für ARexx.
- Nicht getestet: Klicks auf Verweise in MultiView, OS 3.1.
- Nächster Schritt: Installer und Aminet-Paket. Für 1.0 stehen in `compat/matrix.csv` noch einige Wörter auf `untested`.

## `ASSEM` und `EXTERNAL` (Zweig `ace-assem`, mit Michaels Zustimmung in `main`)
- Fertig: Assembler, Objektdateien und Bibliotheken, `REM #using`, `ASSEM`, `EXTERNAL`, `DECLARE … EXTERNAL`, Variablen, die Maschinencode beim Namen kennt (`DECISIONS.md`).
- PC: `make test-host` ohne Fehler, darin Assembler 2458, Objektdateien 14, `tests/run/machine.py` 16 richtig. vamos: `machine.py build/mb5.host build` 88 richtig, 0 falsch (68000 und 68020, `-O0` bis `-O2`). Von Hand: `CreatePort` und `FastRand` aus der `amiga.lib` von ACE.
- vamos: `tests/run/compiled.py` 192 richtig (eine Abweichung bei `outside.bas` im gemeinsamen Lauf, als gleichzeitig ein anderer Test vamos benutzte; allein wiederholt 4 von 4).
- Emulierter 68040, OS 3.2 (`tests/emu/machine.script`): mit `mb5` und `mb5'040` interpretiert, kompiliert für 68000, 68020 und 68040 mit FPU, alle fünf Ausgaben richtig; dazu Aufrufe in `amiga.lib`. Der erste Lauf fand einen Absturz von `mb5'040` (zu wenig Platz für FPU-Register), er ist behoben.
- Noch nicht getestet: 68060, FPU-Befehle in `ASSEM`, Chip-RAM, `SUB … EXTERNAL` aus einem mit ACE übersetzten Modul, echte Hardware.
- Ungeprüft: wie das Original `GLOBAL`-Texte ablegt. Der Messversuch scheiterte an einem Fehler im eigenen Messprogramm.
- Nächster Schritt: M9 (Handbuch, Version 1.0).

## GUI-Builder nach Michaels Test (Zweig `gui-groups`, mit Michaels Zustimmung in `main`)
- „Vertikal“ und „Horizontal“, „In Gruppe setzen“, „Gruppe auflösen“, Meldungen mit dem Namen des Objekts und dem nächsten Schritt.
- PC: `make test-host` ohne Fehler, `test_gui` 92 richtig. Emulierter 68040 (`tests/emu/idegroups.script`): mit `MUIBasic5` und `MUIBasic5'040` bestanden.
- Zeilen im Baum mit der Maus ziehen: von Michael am 2. Januar 2027 mit der Hand geprüft. Im eigenen Testaufbau startet kein Ziehen mit erzeugten Mausbewegungen, auch nicht beim Beispiel `DragnDrop` von MUI; dort ist dasselbe Verschieben über `BUILDER DROP` geprüft.

## M8: MUI-GUI-Builder (mit Michaels Zustimmung in `main`)
- Fertig: Modell, Dateien `.mbgui`, erzeugtes Programm, Fenster mit Baum, Eigenschaften, Vorschau und Menüs. Beschreibung: `GUIBUILDER.md`.
- PC: `make test-host` ohne Fehler, darin `test_gui` 74 und `gui.py` 19 richtig. vamos: `compiled.py` 188, `library.py` 27 richtig, 0 falsch.
- Abnahme im emulierten 68040, OS 3.2 (`tests/emu/idebuilder.script`): Ein Programm mit zwei Fenstern, Liste und Menü entsteht über die ARexx-Befehle des Builders, erneutes Erzeugen lässt eigenen Code unverändert, das kompilierte Programm läuft. Mit der Maus und Tastatur: Objekt einfügen, Namen ändern, Rückgängig.
- Dieselbe Abnahme mit `MUIBasic5'040`: bestanden.
- Nicht getestet: Dateirequester und Rückfrage bei ungespeicherten Änderungen, die Auswahl von Ereignissen im Popup, Vorschau für alle 18 Arten, Doppelklick in der Liste des erzeugten Programms, echte Hardware.
- Falle beim Testen: Nach einem Zweigwechsel `make runtime` laufen lassen. Mit alten `mb5rt.*` endet ein erzeugtes Programm sofort mit Fehler 35.
- Auf demselben Zweig, von Michael gemeldet: Steht dem kompilierten Programm eine andere Datei im Weg (bei `abasic/demo.bas` das alte `Demo`), erklärt die IDE das und lässt einen anderen Namen wählen, vorbelegt mit `.exe`. Der Name gilt, bis der Text geschlossen oder anders gespeichert wird. `tests/emu/ideinway.script` mit beiden Fassungen bestanden. Nicht getestet: Auswahl eines Programms, das es schon gibt.
- Nächster Schritt: `ASSEM` und `EXTERNAL`.

## Aussehen, Syntax unter der Maus, „Neu“ (Zweig `ide-prefs`)
- Fertig, Beschreibung in `GUI.md`: Syntaxfarben in den Voreinstellungen, Zeilennummern und Toolbar nach MUI, Syntax unter der Maus in der Statusleiste, neues Programm in AmigaBASIC, MUIBasic5, QuickBASIC oder ACE.
- Behoben: Nach dem Rückgängigmachen der ersten Änderung blieb die Zeile ohne Farben.
- PC: `make test-host` ohne Fehler, `tests/qbasic/convert.py` 82 richtig.
- Emulierter 68040, OS 3.2: `tests/emu/ideprefs.script` und `tests/emu/ide.script` bestanden. Ein Lauf von `ide.script` davor meldete eine Abweichung: Im Text stand ein Punkt, den das Skript nicht schreibt, vermutlich ein Tastendruck im Testfenster. Der nächste Lauf mit demselben Programm war richtig.
- Nicht getestet: Farbe mit der Maus im Farbfenster wählen, „Standardfarben“, Häkchen für die Syntaxanzeige ausschalten, „Anlegen“ und „Abbrechen“ mit der Maus, Hintergrund mit Muster oder Bild, dunkler Hintergrund, QuickBASIC-Text im Debugger.
- Kleinigkeit: In einem QuickBASIC-Text sind auch Wörter farbig, die nur MUIBasic5 kennt (etwa `handle`).

## M7: Debugger
- Fertig: Haltepunkte, Schritt, Überspringen, Heraus, Anhalten, Variablen, Aufrufliste, `STOP`, `TRON`. Das Programm läuft im Interpreter (`mb5 --debugger`), die Oberfläche bleibt bedienbar. Aufbau: `DECISIONS.md`, ARexx-Befehle: `AREXX.md`.
- PC: `tests/core/debug.py` 28 richtig, `make test-host` ohne Fehler. vamos: `tests/run/compiled.py` 92 richtig, 0 falsch.
- Emulierter 68040, OS 3.2 (`tests/emu/idedebug.script`): bestanden. Ein Tippfehler in einer SUB wird nur mit dem Debugger gefunden und behoben; während ein Programm läuft, wird ein zweites geschrieben und übersetzt; dazu Anhalten, neuer Haltepunkt im laufenden Programm, Haltepunkt mit der Maus, Laufzeitfehler, Beenden bei laufendem Programm.
- Nicht getestet: „Jede Zeile verfolgen“ und `TRON` in der Oberfläche, Doppelklick in der Aufrufliste, `#include`-Dateien, Programme mit Fenstern und Ereignissen im Debugger.
- Grenzen: Variablen lassen sich nur ansehen, nicht ändern. Wartet ein Programm auf eine Eingabe, wirkt „Anhalten“ erst danach. Übersetzte Programme kann der Debugger nicht verfolgen.
- Nächster Schritt: Umwandler für QBasic, er hat nach Michaels Wunsch Vorrang vor den GUI-Buildern (M8).

## QBasic-Umwandler (Zweig `qbasic-converter`)
- Fertig: `mb5 --qbasic ALT NEU`, die Sprachteile dafür im Dialekt MB5, der Textbildschirm eines PC, `REM $DIALECT` in Shell und Oberfläche (`DECISIONS.md`).
- PC: `make test-host` ohne Fehler, `tests/qbasic/convert.py` 63 richtig, `SORTDEMO.BAS` mit allen sechs Verfahren richtig, `NIBBLES.BAS` und `GORILLA.BAS` bis zum Spielende. vamos: `tests/run/compiled.py build/mb5.host build/vamos` 144 richtig, 0 falsch.
- Emulierter 68040, OS 3.2 (`tests/emu/pc.script`): Zeichen, Farben, Tasten, 50 Zeilen, Pausen mit `SOUND`; `SORTDEMO.BAS` mit Quicksort, interpretiert und kompiliert. `tests/emu/idedebug.script`: Der Lauf meldete eine falsche Erwartung im Test (`start` statt `breakpoint`); sie ist berichtigt, die Ausgabe dieses Laufs stimmt mit ihr überein.
- Emulierter 68040 (`tests/emu/nibbles.script`): `NIBBLES.BAS` bis „Game Over“, interpretiert und kompiliert. Das Skript meldete „pc keys - no output“; das war die Erwartung eines anderen Tests im selben Ordner, `nibkeys` liegt jetzt in `tests/emu/nibbles` (seitdem nicht wiederholt).
- Emulierter 68040 (`tests/emu/gorilla.script`): `GORILLA.BAS` bis zum Spielende, interpretiert und kompiliert; Grafik aus `tests/run/mb5/pcdraw.bas` mit denselben Werten wie auf dem PC.
- Nicht getestet: Klang und Stimmung von `PLAY`, Steuerung der Schlange von Hand, Punkte sammeln; DOS-Bildschirm auf der Grafikkarte und mit Screenmode-Requester, andere Prozessoren, echte Hardware.
- `VIEW`, `WINDOW`, `PMAP`, `POINT(n)`, `DRAW`, Linienmuster bei `LINE` und Muster bei `PAINT` sind da (`tests/run/mb5/pcview.bas`, auf dem PC, in vamos und auf dem emulierten 68040, interpretiert und kompiliert, mit denselben Werten). Werte aus dem Handbuch von QuickBASIC 4.5 stimmen.
- Fehlt noch: die Farben 32 bis 255 von `SCREEN 13`; `X` und `=` in `DRAW`, die `VARPTR$` brauchen (Fehler 5).
- Menüpunkt „QBasic-Programm umwandeln...“ (Amiga+5, ARexx `QBASIC`): Das Ergebnis ist ein neuer, ungespeicherter Text, die alte Datei bleibt; die Änderungen stehen mit der Zeile im neuen Text in den Meldungen. Emulierter 68040 (`tests/emu/qbasic.script`): Menü, Dateiauswahl, Meldungen, Start des neuen Programms, Ablehnen einer Datei, die kein Text ist. Bestanden. Nicht getestet: mehrere Dateien auf einmal, Doppelklick auf eine dieser Meldungen.
- Nicht mit einem PC verglichen: welche Punkte ein Kreis hat (nach einer Explosion in `GORILLA.BAS` bleiben einzelne Punkte stehen), negatives Seitenverhältnis bei `CIRCLE`.
- Behoben: `DEF FNname` ergab in den Dialekten ACE und MB5 immer 0 (Commit 6294a1a, Test `tests/run/deffn.b`).
- Von Michael am 2. Januar 2027 bestätigt: Der Dialekt MB5 kennt fest `DO … LOOP`, `SELECT CASE`, `TYPE`, `FUNCTION`, `REDIM`, `SCREEN` mit ein bis vier Zahlen, `DRAW`, `PMAP` sowie `VIEW` und `WINDOW` für Grafik.

## Fehlende ACE-Befehle (Zweig `ace-words`, baut auf `qbasic-converter` auf)
- Fertig: `STARTSWITH`, `ENDSWITH`, `RINSTR`, `LPAD$`, `RPAD$`, `REPEAT$`, `REVERSE$`, `REPLACE$`, `BIN$`, `FMT$`, `SHL`, `SHR`, `ASSERT`, `DAY`, `ARG$`, `ARGCOUNT`, `SIZEOF` (Typen und einfache Variablen). `OPTION` mit den Schaltern von ACE wird angenommen und hat keine Wirkung, auch `t+` nicht. Argumente für ein Programm: `mb5 --run DATEI ARGUMENT...`.
- In ACE und MB5 rechnen `MOD` und `NOT` auch mit LONG, `&H` hat bis zu acht Stellen, und `RANDOMIZE` mit derselben Zahl ergibt in ACE dieselbe Folge.
- PC: `make test-host` ohne Fehler, `tests/run/expected.py` 246 richtig. Von den Testprogrammen von ACE 3.0.1 (ohne Fehler-, Fenster- und Gadget-Tests) laufen 123 wie dort erwartet; den übrigen fehlen vor allem `STRUCT`, `CLASS`, `ATOM`, `ALLOC`, `BIND` und `INVOKE`.
- vamos: `tests/run/compiled.py` 152 richtig, 4 Abweichungen, alle bei `sleepfor.b`: Beim Vergleichslauf auf dem PC dauerte die Pause länger als erlaubt. Allein wiederholt 4 von 4 richtig.
- Nicht getestet: diese Befehle im Emulator. 41 Wörter sind in `compat/matrix.csv` noch offen.
- `STRUCT` mit Feldern, Zeigern und Strukturen in Strukturen, `ALLOC`, `FREE`, `CLEAR ALLOC`, `CSTR`, `GET` und `PUT` mit Strukturen, `*%a`, `*&a`, `*!a`, `@a`, `++a`, `--a` (`tests/run/struct.b`). Alle Strukturtests von ACE laufen im Interpreter. vamos: `compiled.py` 160 richtig, 0 falsch. `@` auf Variablen und Felder von Hand in vamos geprüft (68000, 68020).
- Grenzen: Der Compiler lässt Zugriffe auf Strukturen von der Laufzeit erledigen, sie sind also nicht schneller als im Interpreter. `DIM … ADDRESS` und `STRING … ADDRESS` fehlen.
- Mit ACE im Emulator zu messen (ACE läuft nicht in vamos): Vorzeichen von `BYTE`, `&HFFFF`, `RINSTR(0, …)`, `SHL` mit 32 und mehr Stellen, `SIZEOF` eines Zeigers.
- `ATOM`, `CLASS`, `EXTENDS`, `METHOD`, `GENERIC`, `TYPECASE`, `BIND`, `INVOKE`, `INVOKABLE` und `@Sub` (`tests/run/objects.b`). Alle Tests von ACE dazu laufen im Interpreter. `expected.py` 282 richtig, vamos: `compiled.py` 164 richtig, 0 falsch. Nicht im Emulator gelaufen.
- `GLOBAL`, `COMMON`, `HANDLE`, `DIM … ADDRESS`, `STRING … ADDRESS`, `SIZE` (`tests/run/global.b`, `address.b`).
- Meldungen sagen, was fehlt und was stattdessen dasteht, auch auf Deutsch. Noch nicht im Emulator gesehen.
- `ERR` und `ERROR ON` wie in ACE, `ON … GOTO` und `ON … CALL`, Ereignis `WINDOW`, `MESSAGE`, `SERIAL`, `CHIPSET`, `STYLE`, `PRINTS`, `BLOCK`, `OPTION DIALECT` (`tests/run/events.b`, `ports.b`, `dialect.b`, `tests/core/devices.py`). Auf dem PC und in vamos geprüft, `SERIAL` nur auf dem PC mit einer Schleife.
- Übersetzt, nicht ausgeführt: `FONT`, `BEVELBOX`, `POTX`, `POTY`, `SCREEN FORWARD`, `SCREEN BACK`, `SCREEN(n)`, `ON WINDOW`. Der Test dafür ist `tests/emu/acewin.b`.
- vamos: `tests/run/compiled.py` 184 richtig, 0 falsch. 24 Wörter sind in `compat/matrix.csv` noch offen.
- Emulierter 68040, OS 3.2 (`tests/emu/acewords.script`): alle 28 Vergleiche richtig, darunter `CALLBACK` mit echten Hooks und `TASKPROC`, interpretiert und kompiliert. `FONT`, `STYLE`, `BEVELBOX` und Fenster auf der Workbench auf Bildern geprüft.
- Alle Bildschirmarten 5 bis 13 öffnen sich dort, Art 13 mit 8, 16 und 24 Bit. Picasso96 kennzeichnet seine Modi nicht mit `DIPF_IS_FOREIGN`, deshalb wurden sie bis Commit 107124b nicht gefunden; auch `SetEnv MUIBasic5 rtg` wirkte dort nicht.
- Übersetzt, nicht getestet: `COLOR r,g,b` auf eigenen Bildschirmen mit 256 Farben mischt die Farbe jetzt (vorher die ähnlichste, im Test war sie wie der Hintergrund). Nicht angesehen: `COLOR r,g,b` auf der Workbench.
- Schlüsselwörter in Großbuchstaben beim Laden und nach der Eingabetaste (`GUI.md`), `tests/emu/idecaps.script` im Emulator gelaufen, PC: `tests/core/test_lex.c`. Nicht getestet: Programm in QuickBASIC dabei, Umwandlung in sehr langen Programmen auf langsamen Prozessoren.
- `GADGET` mit allen Arten, `MSGBOX`, `INPUTBOX`, `INPUTBOX$`, `FILEBOX$`: im Emulator (68040, OS 3.2, `tests/emu/acegadget.script`) mit der Maus bedient, interpretiert und kompiliert. Im letzten Lauf wichen die beiden Eingabefenster der kompilierten Fassung ab, weil fremde Tastendrücke („unter“) hineingingen; im Lauf davor stimmten sie. PC: `make test-host` ohne Fehler, `compiled.py` 188 richtig.
- Nicht getestet: Schalter auf eigenen Bildschirmen, mit anderer Schrift (`GADGET FONT`), unter OS 2.0 und 3.1, senkrechte Schieber von GadTools, Datei in `FILEBOX$` auswählen (nur Abbruch).
- „Gehe zu Zeile“ (Amiga+L): `tests/emu/idegoto.script` bestanden.
- `SAYSAVE` (nur MB5): `tests/core/saysave.py` 17 richtig; emulierter 68040 mit `narrator.device` von 1.3 (`tests/emu/saysave.script`) interpretiert und kompiliert bestanden, die Dateien sind in beiden Fällen gleich und enthalten dieselben Abtastwerte wie beim Sprechen. Den Dateirequester hat Michael benutzt; seitdem ist er einer zum Speichern (ab OS 2.1) mit klarem Titel, im Emulator geprüft, ebenso die Auswahl in `FILEBOX$`. Nicht getestet: Abbruch mit Ctrl-C währenddessen, ein neueres `narrator.device` (37).
- Hilfe und Fehlermeldungen zu `SAY`, `SAYSAVE` und `TRANSLATE$` sagen, welche Dateien von der Workbench-1.3-Diskette nach `DEVS:` und `LIBS:` gehören (Wunsch von Michael). Gehört auch ins Handbuch (M9). Nicht in der IDE angesehen.
- Fassungen für 68040 bis 68060 mit FPU: `make cpu040` baut `build/040/MUIBasic5'040` und `mb5'040`. vamos: Meldung auf 68000 und 68020, Lauf auf 68040. Emulierter 68040 (`tests/emu/cpu040.script`): IDE-Test mit `MUIBasic5'040` bestanden, sie findet `mb5'040`. Sekunden im Interpreter, erst mit `mb5`, dann mit `mb5'040`: Zählen 3,1 und 2,3, SINGLE 1,8 und 1,0, DOUBLE 1,6 und 1,0, `SIN` und `SQR` 0,32 und 0,18, Texte 1,1 und 1,0. Gemessen mit JIT; ein echter Prozessor kann anders abschneiden. Nicht getestet: 68060, echte Hardware, die Meldung beim Start von der Workbench.
- Übersetzen: Ein Programm mit 3000 Zeilen brauchte 128 Durchgänge, um die Sprünge zu kürzen, jetzt 4 (17 und 0,9 Sekunden auf dem emulierten 68040). 486 Übersetzungen der Testprogramme sind Byte für Byte wie vorher, `compiled.py` 188 richtig.
- Nächster Schritt: `ASSEM` und `EXTERNAL` brauchen eine Entscheidung.

## M6: Oberfläche
- Fertig, im emulierten Amiga (68040, OS 3.2, MUI 5) gelaufen: Hauptfenster mit Menüs nach `GUI.md`, Toolbar, Registern, Meldungen und Statusleiste; Öffnen (auch tokenisierte Dateien), Speichern, Rückfragen; Übersetzen und Starten mit Fehlerliste und Sprung; Suchen und Ersetzen; Voreinstellungen; Befehlsliste (199 Befehle, `ide/help`); englische Texte und deutscher Katalog (`ide/locale`, `make locale`); ARexx-Port (`AREXX.md`).
- `tests/emu/ide.script`: Ein Programm wird über ARexx geschrieben, übersetzt, berichtigt und gestartet; dazu 50 Start/Ende-Zyklen. Bestanden. `tests/emu/idehand.script`: dasselbe mit Maus und Tastatur, mit Bildern. Bestanden.
- Auf dem PC in `make test-host`: `test_messages` 10, `check_texts.py` (Katalog, Hilfe, Fehlertexte) 0 falsch.
- Speicher: MUI 5 selbst verliert je Anwendung rund 200, je Fenster und je Bild rund 310 Bytes (`make leak`, `tests/ide/leak.c`, ohne unseren Code). Die Oberfläche verliert je Start 5546 Bytes, ein gleich aufgebautes reines MUI-Programm 5617.
- `tests/emu/iderest.script`: Start über das Icon, Voreinstellungen speichern und beim nächsten Start laden, Dateiauswahl, FDConvert, Direktmodus, „Über MUI“. Bestanden.
- Nicht getestet: Voreinstellungen unter eigenem Namen, MUI-Einstellungen, mehrere FD-Dateien auf einmal, Workbench mit 256 oder weniger Farben, OS 3.1, 68060.
- Fehlt noch: Handbuch, Projektdatei (Format mit Michael klären), GUI-Builder (M8). Einzelheiten hinter Meldungen wie „text expected“ sind nur englisch.

Offene Fragen an Michael: Format der Projektdatei; Dialekt für neue Texte (zurzeit AmigaBASIC); ob die Wahl eines Prozessors sofort übersetzen soll (zurzeit ja, das Programm landet neben dem Quelltext); die zusätzlichen Menüpunkte Wiederherstellen, Weitersuchen und Direktmodus.

## M5: Amiga-Befehle
- Fertig: `PEEK`, `PEEKW`, `PEEKL`, `POKE`, `POKEW`, `POKEL`, `VARPTR`, `SADD`. `tests/run/memory.py`: Interpreter und 4 Compilerziele in vamos richtig.
- Fertig: `WINDOW`, `SCREEN`, `PALETTE`, `PSET`, `PRESET`, `POINT`, `LINE`, `CIRCLE`, `PAINT`, `AREA`, `AREAFILL`, `PATTERN`, `GET`, `PUT`, `SCROLL` und Text im Fenster, in Interpreter und Compiler (`runtime/amiga/screen.c`).
- Fertig: `ON TIMER/MOUSE/MENU/BREAK/COLLISION`, `MENU`, `MOUSE`, `STICK`, `STRIG`, `SLEEP`, `OBJECT.*`, `COLLISION`. Auf dem PC: `tests/core/events.py` 17, `test_object` 178, `test_area` 2000, alle richtig; übersetzte Ereignisse in vamos (`tests/run/events.py`) 4 von 4.
- Emulierter 68040 mit OS 3.2, 1.1.2027: 62 von 62 Zeichnungen Punkt für Punkt wie im Original (Interpreter, 68000, 68020, 68040 mit FPU), Ereignisse und Objekte ebenso bis auf begründete Abweichungen, `demo.bas` der Extras-Diskette läuft.
  Wiederholen: `wsl sh tools/run-event-tests.sh`, `wsl sh tools/run-graphics-tests.sh`, dann `tools/run-uae.ps1` mit `events.script`, `objects.script`, `graphics.script` oder `mouse.script` aus `tests/emu`.
- Fertig: `SOUND`, `WAVE` (audio.device). Rechnung auf dem PC (`test_sound`), Warteschlange und Dauer auf dem emulierten Amiga geprüft. Michael hat `SOUND 440,18.2` gehört (1.1.2027).
- Fertig: Fenster auf der Workbench, auch im RTG-Modus, und `SCREEN` auf der Grafikkarte (`tests/emu/wb.script`, TrueColor-Workbench unter Picasso96). Die 62 Zeichnungen stimmen auch dort. Größe ändern von Hand hat Michael mit der Demo geprüft.
- Doppelklick geprüft. Ein Tastaturtest bekam einmal andere Zeichen als gesendet, vermutlich wurde am PC getippt; der nächste Lauf war richtig.
- Nicht getestet: Joystick, Workbench mit höchstens 256 Farben, OS 2.0 und 3.1, 68060, echte Hardware.
- Nachzumessen: Codes von `INKEY$` für Sondertasten.
- Offen: Die Meldung „could not open commodities…“ im Testsystem. Sie kommt nicht von mb5, vermutlich von `AsyncWB`.
- Fertig: `LIBRARY`, `DECLARE FUNCTION … LIBRARY`, `CALL` von Bibliotheken und Maschinencode. `tests/run/library.py`: PC 24, übersetzt für 68000 und 68020 in vamos 40, alle richtig; der Interpreter auf dem Amiga gibt dasselbe aus. Aufrufe, die in ein Fenster zeichnen, sind noch nicht getestet.
- Fertig: FD-Werkzeug `mb5 --bmap`. Die 18 Dateien von 1.3 und 75 der 76 von NDK 3.2 werden umgewandelt; `cia_lib.fd` hat nur Routinen mit A6. Nicht getestet: FD-Dateien des NDK 3.1, sie liegen nicht vor.
- Fertig: `SAY`, `TRANSLATE$` und die Geräte `SCRN:`, `KYBD:`, `LPT1:`, `COM1:`. `say.py` 15, `devices.py` 114 richtig. Nicht getestet: serielle Verbindung mit einem Gegenüber, Drucker, der Text der Meldung bei fehlendem `narrator.device`.

### Programme der Extras-Diskette
Emulierter 68040 mit OS 3.2, 1.1.2027, `wsl sh tools/run-extras-tests.sh`, dann `tests/emu/extras.script`; 4 von 4 Messprogrammen wie im Original.

| Programm | Stand |
|---|---|
| `SaveILBM`, `LoadILBM-SaveACBM`, `LoadACBM` | laufen (Interpreter, 68000, 68040). Farben und Fensterinhalt der Dateien wie im Original, nur Titel und Rahmen des Fensters sehen unter 3.2 anders aus. |
| `ConvertFD` | läuft, `dos.bmap` Byte für Byte gleich |
| `Demo` | läuft; endet nur berichtigt von selbst (siehe `DECISIONS.md`) |
| `Library`, `BitPlanes`, `Screen`, `Picture`, `Picture2`, `Music`, `Speech` | laufen, Bild angesehen, Ctrl-C beendet sie. Den Klang von `Music` und `Speech` hat niemand gehört. |
| `ScreenPrint` | zeichnet; Drucken nicht getestet |
| `Terminal` | startet und endet mit Ctrl-C; Übertragung nicht getestet |
| `ObjEdit` | startet und zeigt den Editor; Zeichnen, Laden und Speichern nicht getestet |

- `PTAB` auf dem emulierten 68040: 25 von 25 Zeilen wie im Original, Interpreter und übersetzt (`tests/emu/ptab.script`).
- Alle Wörter von AmigaBASIC sind eingebaut. Die 84 offenen Zeilen der Matrix gibt es nur in ACE.
- Nächster Schritt: Abnahme von M5 durch Michael.

## M4: Compiler
- `mb5 [--cpu 68000|68020|68030|68040|68060] [--fpu] --compile DATEI ZIEL` schreibt ein Programm für den Amiga. `make mb5 runtime` baut das Werkzeug und die Laufzeitdateien `mb5rt.*`.
- `-O1` (Voreinstellung): Ganzzahlen, SINGLE, DOUBLE, Vergleiche, Schleifen, Felder bis drei Dimensionen und einfache Textoperationen als eigener Code. `-O2` ist noch wie `-O1`, `-Os` fehlt.
- `CHAIN` und `RUN "datei"` zwischen kompilierten Programmen, Präprozessor von ACE, eigene DOUBLE-Routinen ohne FPU: siehe `DECISIONS.md`.
- `mb5 --compile` überschreibt keine Programmtexte (`.bas`, `.b`, `.h`).
- Messwerte, emulierter 68030/50 mit 68882, OS 3.2, 20 Runden in Sekunden (`tests/emu/bench.script`; `TIMER` zählt bei uns nur ganze Sekunden):

| | 68000 `-O1` | 68020 `-O1` | 68020 FPU `-O1` | ACE 3.0.1 |
|---|---|---|---|---|
| Zählschleife | 0 | 1 | 0 | 0,8 |
| Sieb | 1 | 1 | 2 | 3,7 |
| SINGLE | 1 | 1 | 0 | 0,5 |
| `SIN`, `SQR` | 4 | 4 | 1 | 0,1 |
| Text | 3 | 3 | 3 | 0,4 |

  Gemessen vor den schnelleren Funktionen für SINGLE und vor den eigenen DOUBLE-Routinen.
- `wsl make test-host`: alles bestanden (Präprozessor 33, Direktmodus 15, 16 Programme mit 654 Zeilen, Matrix 283 Wörter).
- vamos (`tests/run/compiled.py`): 19 Programme für 68000 und 68020, `-O0` und `-O1`, 76 Läufe, 0 falsch. vamos kann keine FPU und rechnet mit der des PC, wenn ein Programm die mathieee-Bibliotheken benutzt.
- Emulierter A500 (68000, 7 MHz, Kickstart 47.115, `tools/run-a500.ps1`): 18 von 18 Programmen richtig, 68020-Programm wird abgelehnt. Eine Runde der Messprogramme: 1 s, Text 3 s.
- WinUAE, 68040 mit OS 3.2 (`tests/emu/compiled-040.script`, 30 s): 19 Programme auf 4 Zielen (68000, 68020, 68020 mit FPU, 68040 mit FPU) mit `-O1`, dazu 2 weitere Vergleiche: 78 von 78 richtig. Der Compiler lief dort auch selbst, auch über den Pfad aus einem anderen Verzeichnis.
- WinUAE, 68030/50 mit 68882: 17 Programme auf 3 Zielen mit `-O1`, 51 Läufe, 0 falsch. Stand vor den letzten Änderungen.
- DOUBLE und SINGLE ohne FPU: 200.000 Zufallsrunden für 68000 und 68020 gleich wie auf dem PC (`make soft-test`, `tests/run/soft.sh`).
- ACE-Quelltexte mit Präprozessor: 269 von 294 Beispielen und Hilfsprogrammen angenommen. Ohne ihn waren es 275, weil `#`-Zeilen übersprungen und unbekannte Namen geduldet wurden. Von den 25 übrigen sind die häufigsten Gründe am Original geklärt (`DECISIONS.md`), die anderen nicht.
- Startprüfung: Programme für einen besseren Prozessor enden mit Meldung und Code 20. Die Meldung beim Start von der Workbench ist nicht getestet.
- Matrix, Compiler: 134 Wörter gleich wie im Interpreter, 8 brauchen den Programmtext, 3 ungetestet, 138 offen (M5).
- Nicht getestet: 68060, echte Hardware, `CHAIN` mit allen Zielen außer im Programm `link`, Start von der Workbench.
- Fensterflackern vom 1.1.2027, 18:10 Uhr: `Shield` in `tools/uae-window.ps1` legt das Fenster jetzt höchstens einmal je Lauf nach hinten. In drei Läufen seither je einmal gezählt.
- Offene Fragen an Michael: Präprozessor und `CHAIN` so in Ordnung?
- Lauffähige Zwischenstände liegen in `local/Workbench/MUIBasic-Dev` (nicht im Repo).

## Abnahme M4
| Punkt | Stand |
|---|---|
| VM und alle Compilerziele liefern gleiche Ergebnisse | erfüllt für 68000, 68020, 68020 mit FPU und 68040 mit FPU. 68060: nur übersetzt, nicht ausgeführt. |
| Ein 68000-Programm läuft auf einem emulierten A500 | erfüllt, 18 von 18 Programmen |
| Messwerte gegen ACE 3.0.1 | liegen vor (Tabelle oben). Schneller bei Ganzzahlen, langsamer bei `SIN`, `SQR` und Text. |
| Startprüfung auf CPU und FPU | erfüllt; Meldung beim Start von der Workbench nicht getestet |
| Optimierer stufenweise | `-O0` und `-O1`. `-O2` ist gleich `-O1`, `-Os` und einzeln abschaltbare Prüfungen und Optimierungen (Projektbeschreibung, Abschnitt 5) fehlen noch. |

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
- Vorschlag an amiga-mui/texteditor: von Michael eingestellt am 2.1.2027: https://github.com/amiga-mui/texteditor/issues/41

## M1, Punkt 4: Zahlen
- Rund 230 Ausdrücke im Original gemessen, Regeln in `docs/NUMBERS.md`, Vergleichswerte in `tests/amigabasic/original/`.

## Abnahme M1
Für alle vier Punkte ist der Weg entschieden (`DECISIONS.md`). Der Editor erreicht das Ziel auf dem 68030/50 nur mit den zwei Änderungen an TextEditor.mcc. Sie sind dort vorgeschlagen (Issue 41).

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
- `editbench` verliert je Öffnen und Schließen rund 1200 Bytes, auch mit reinem TextEditor.mcc ohne unsere Klassen. Ursache geklärt: Das verliert MUI 5 selbst (siehe M6).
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
Siehe M4.

## Nicht getestet
- Interpreter auf echter Hardware, auf dem 68000 und ohne FPU unter AmigaOS; Geschwindigkeit
- `LPRINT` und `LLIST` mit `PRT:`; `INKEY$` mit gedrückter Taste auf dem Amiga (auf dem PC geprüft)
- `MUIBasic5` nach der geänderten Linkzeile: übersetzt ohne Warnung, `tests/emu/muiwindow.script` noch nicht wiederholt
- `run-uae.ps1`, seit die Fensterfunktionen in `tools/uae-window.ps1` liegen (`run-amigabasic.ps1` benutzt sie erfolgreich)
- Editor auf echter Hardware, mit proportionaler Schrift, mit Zeilen über 1024 Zeichen und mit ESC-Zeichen im Text; Farben nach Rückgängig und nach Einfügen aus der Zwischenablage
- 68000-Laufzeit von ACE aus dem Quellcode (nicht gebaut); Bildschirm- und Gadget-Tests mit dem eigenen Bau
- `run-uae.ps1` mit eingebautem Ausgabevergleich als Ganzes. Der Vergleich (`tools/compare-output.ps1`) wurde mit den Ausgaben des ACE-Laufs geprüft, auch der Fehlerfall.
- `Makefile` und `tools/setup-env.sh` unter Linux
- `tools/run-uae.sh` (FS-UAE) gibt es noch nicht

## Offene Fragen
- WinUAE-Fenster am 1.1.2027: 12 von 15 hat das Testskript selbst hart beendet, 3 endeten früh mit Exitcode 0 (Michael hat einige Fenster geschlossen). Kein Absturz in Ereignisanzeige, WER oder WinUAE-Ordner nachweisbar. Ein weiterer Lauf mit normalem Schließen verlief ohne Auffälligkeit.
- Im Testsystem ist TextEditor.mcc 15.55 installiert. `MUIM_TextEditor_TestPos` gibt es laut Projektbeschreibung erst ab 15.56.
- Oberfläche der IDE: Vorgabe in `GUI.md`. Offen sind dort Tastenkürzel, Statusleiste und Toolbar.
