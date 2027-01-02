# Entscheidungen

## 2027-01-01 – WinUAE für Emulatortests auf Michaels Rechner
**Entscheidung:** Unter Windows laufen die Emulatortests mit WinUAE über `tools/run-uae.ps1`. FS-UAE (`tools/run-uae.sh`) bleibt für Linux vorgesehen.
**Grund:** WinUAE und das Testsystem sind dort eingerichtet. Ein zweiter Emulator brächte nichts.

## 2027-01-01 – Tests laufen auf einer Kopie des Testsystems
**Entscheidung:** `run-uae.ps1` kopiert `local/Workbench` nach `local/test/Workbench` und erzeugt `local/test/mb5-test.uae`. `local/Work` wird ohne Kopie nur lesbar eingebunden.
**Grund:** Michaels Workbench und seine WinUAE-Konfigurationen sollen unverändert bleiben.

## 2027-01-01 – Emulatortests nur nach Ankündigung
**Entscheidung:** WinUAE wird auf Michaels Rechner nur nach Vorankündigung gestartet (von Michael so erlaubt), ein Start je Aufruf, keine automatische Wiederholung.
**Grund:** Die Testfenster haben ihn bei der Arbeit gestört.

## 2027-01-01 – Repo bleibt öffentlich
**Entscheidung (Michael):** Das GitHub-Repo bleibt zunächst öffentlich, abweichend vom Projektplan.
**Grund:** Einfacher für Pull und Commit.

## 2027-01-01 – ACE wird auf dem PC gebaut, nicht im Emulator
**Entscheidung:** `tools/build-ace.sh` baut ACE mit vbcc unter Windows. Getestet wird im Emulator.
**Grund:** Das Testsystem hat keinen C-Compiler, die Original-Makefiles brauchen eine Unix-Shell auf dem Amiga. vbcc ist auch der Compiler des ACE-Projekts. Für vbcc 0.9i pre erhält `ieee_math.s` beim Bau zusätzliche Namen; der Quellcode bleibt unverändert.

## 2027-01-01 – `amiga.lib` nie mit `-lamiga` angeben
**Entscheidung:** Gelinkt wird ohne `-lamiga`: `m68k-amigaos-gcc -mcrt=nix20 -m68020 -msoft-float -s -Wl,-u,___stkinit -o programm *.o`. Die `amiga.lib` bleibt benutzbar (`DoMethod`, `HookEntry`, später ReAction), der Compiler hängt sie selbst hinter die C-Bibliothek.
**Grund:** Mit `-lamiga` kommt `sprintf()` aus der `amiga.lib`. Es liefert keine Länge zurück und hat den Editor-Prototyp in fremden Speicher schreiben lassen.

## 2027-01-01 – 65536 Bytes Stack für alle MUI-Programme
**Entscheidung:** `__stack = 65536` zusammen mit `-Wl,-u,___stkinit`, derselbe Wert im Programm-Icon.
**Grund:** MUI 5 braucht viel Stack (Michael: mindestens 36000, üblich 65000). Im laufenden Prototyp nachgemessen: 65536 Bytes, beim Öffnen des Fensters über 62000 frei.

## 2027-01-01 – M1, Punkt 1: Editor als Unterklasse von TextEditor.mcc
**Frage:** Ist `MB5Editor` mit 3000 Zeilen, Syntaxfarben und Zeilennummern auf einem 68030/50 flüssig? Grenze, vor der Messung festgelegt: 50 ms je Taste.

**Ergebnis:** Die Funktion stimmt (keine falsche Farbe in allen Prüfungen). Auf dem 68040 des Testsystems mit JIT ist alles schnell. Auf dem emulierten 68030/50 ist das Tippen **zu langsam**. Mittel je Taste:

| Betriebsart | Farben | Anfang | Mitte | Ende |
|---|---|---|---|---|
| NoWrap | an | 204 ms | 120 ms | 140 ms |
| NoWrap | aus | 90 ms | 102 ms | 114 ms |
| SoftWrap | an | 19 ms | 42 ms | 62 ms |
| SoftWrap | aus | 8 ms | 17 ms | 33 ms |

Scrollen um eine Zeile 25 ms, um 20 Zeilen 64 ms. Laden mit Farben 2,8 s. 100 Zeilen einfügen 5,6 s.

**Ursachen:**
- NoWrap: TextEditor.mcc misst nach jeder Textänderung alle Zeilen neu (`LongestLine()`), auch ohne Farben. Das kann die Unterklasse nicht verhindern.
- Farben: Jeder `SetBlock` kostet rund 15 ms. Lesen, Zerlegen und Vergleichen einer Zeile kosten zusammen nur 4 ms.
- SoftWrap ist kein Ausweg: Die Klasse bricht dann am Fensterrand um. Lange Zeilen belegen mehrere Bildschirmzeilen, die Zeilennummern passen nicht mehr, und waagerechtes Scrollen gibt es nur mit NoWrap.

**Entscheidung:** TextEditor.mcc bleibt die Grundlage, kein Fork. Wie im Projektplan vorgesehen:
1. Gefärbt wird erst in einer kurzen Tipppause, sichtbare Zeilen zuerst, der Rest in Portionen.
2. Bei amiga-mui vorschlagen, dass NoWrap nach einer Änderung nur die geänderte Zeile misst. Alle Zeilen nur dann, wenn die bisher längste kürzer wird.

Die SoftWrap-Werte ohne Farben zeigen, was beides zusammen ungefähr bringen kann. Das ist eine Schätzung, nicht gemessen.

**Genauigkeit:** WinUAE, 68030 zyklengenau mit 50 MHz, Workbench auf der emulierten Grafikkarte. Eine Testschleife lief mit 84 ns statt der aus den Taktangaben erwarteten 160 ns. Echte Hardware kann also bis etwa doppelt so lange brauchen. Wiederholen mit `tools/run-uae.ps1 tests/emu/editbench.script -Cpu 68030-50 -Timeout 900`, auf echter Hardware mit `editbench BENCH`.

## 2027-01-01 – Editor: Färben in der Tipppause, Änderung an TextEditor.mcc
**Entscheidung:** `MB5Editor` merkt sich beim Tippen nur, welche Zeilen neue Farben brauchen. Gefärbt wird nach rund 120 ms ohne Änderung, sichtbare Zeilen zuerst, in Stücken von höchstens etwa 50 ms.

**Zwei kleine Änderungen an TextEditor.mcc** sind lokal gebaut und gemessen (`local/texteditor-src/*.patch`, Stand `master` nach 15.56, LGPL). An amiga-mui gehen sie nur mit Michaels Zustimmung:
1. Jede Zeile merkt sich ihre Breite. Nach einer Änderung wird nur die geänderte Zeile neu gemessen, nicht der ganze Text.
2. Wird die getippte Zeile zur längsten, zeichnet die Klasse nicht mehr alle sichtbaren Zeilen neu.

**Messung** (emulierter 68030/50, 3000 Zeilen, Mittel je Taste, Farben an; Grenze 50 ms):

| TextEditor.mcc | Anfang | Mitte | Ende |
|---|---|---|---|
| 15.55, installiert | 191 ms | 98 ms | 109 ms |
| 15.56, selbst gebaut | 174 ms | 83 ms | 94 ms |
| mit beiden Änderungen | 14 ms | 27 ms | 40 ms |

**Grenzen:** Return ganz oben braucht weiter 154 ms, weil alles darunter verschoben wird. Nach dem Einfügen von 100 Zeilen dauert es 16 s, bis alle gefärbt sind; tippen kann man währenddessen. Die Genauigkeit ist wie im vorigen Eintrag.

**Folge:** Mit der heute veröffentlichten Klasse ist der Editor auf einem 68030/50 mit 3000 Zeilen nicht flüssig, auf schnelleren Rechnern schon.

## 2027-01-01 – M1, Punkt 2: AmigaBASIC als Referenz
- **Weg:** `tools/run-amigabasic.ps1` startet WinUAE mit Kickstart 1.3 und emuliertem 68000. Die Startdatei ruft `AmigaBASIC <Programm>` auf. Das Programm schreibt seine Ausgabe in eine Datei und endet mit `SYSTEM`. Mehrere Programme je Lauf sind möglich.
- **Grund:** Braucht keine Tastatureingaben und keine Bilderkennung.
- **Grenzen:** Bei einem Fehler wartet AmigaBASIC auf einen Klick. Der Lauf endet dann mit Zeitüberschreitung und Screenshot, die folgenden Programme laufen nicht mehr. Blöcke (`IF`, `WHILE`, `FOR`, `SUB`) prüft AmigaBASIC schon vor dem Start (am 1.1.2027 nachgemessen, siehe M2). Grafik und Ton lassen sich so nicht vergleichen.

## 2027-01-01 – M1, Punkt 3: Tokenformat
- **Ergebnis:** Format vollständig genug bestimmt, um Programme zu lesen, siehe `TOKENFORMAT.md`.
- **Entscheidung:** Der Leser kommt in M2 nach `core/`. Die Dateipaare in `tests/amigabasic/original/` sind seine Tests.
- **Abweichung vom Original:** Beim Umwandeln nach ASCII bleiben alle Zeichen erhalten, auch das `ü` in Kommentaren.

## 2027-01-01 – M1, Punkt 4: Zahlen
- **Gemessen:** siehe `NUMBERS.md`. AmigaBASIC rechnet mit IEEE-Zahlen, 32 und 64 Bit.
- **Entscheidung:** SINGLE und DOUBLE werden IEEE 32 und 64 Bit, auf allen Zielen. Im Dialekt `AMIGABASIC` gelten Ausgabeformat, Rundung zur geraden Zahl, Vergrößern statt Überlauf bei Ganzzahlen und Fehlernummern wie gemessen.
- **Tests:** `tests/amigabasic/original/arith.out` und `format.out` sind die Vergleichswerte für VM und Laufzeit (M3).

## 2027-01-01 – Zielsystem und Menüs der IDE
- **Entscheidung (Michael):** Erzeugte Programme laufen ab AmigaOS 2.0, kein Ziel AmigaOS 1.3. Die IDE bekommt ein Menü „Edit“ und im Menü „Build“ das Häkchen „FPU verwenden“.
- **Grund:** Für 1.3 müsste die Laufzeit ohne alle Funktionen ab 2.0 auskommen, und MUI gibt es dort nicht.
- Einzelheiten in `GUI.md`.

## 2027-01-01 – Zahlen selbst in Text umwandeln
- **Entscheidung:** `core/src/mb5_num.c` wandelt Gleitkommazahlen mit Ganzzahlrechnung um, nicht mit `printf`.
- **Grund:** Das Ergebnis ist exakt und auf jedem System und mit jeder C-Bibliothek gleich.

## 2027-01-01 – Lizenz Apache 2.0
- **Entscheidung (Michael):** MUIBasic5 erscheint unter Apache 2.0. ACE-Code kommt nur aus dem Apache-Stand (ab 3.1.0), nichts aus `ab2ascii`. Vergleichscompiler bleibt 3.0.1, bis 3.1.0 erschienen ist; dann läuft die Testreihe neu.
- **Grund:** ACE-Compiler und -Laufzeit stehen mit David Benns Erlaubnis jetzt unter Apache 2.0. Eine Laufzeit-Ausnahme ist nach unserem Verständnis nicht mehr nötig.
- **Hinweis von Manfred:** Der MUI-Code in ACE ist noch wenig erprobt. Fehler sammeln und Michael als Meldung für Manfred vorlegen.

## 2027-01-01 – M2: Parser und Prüfung
- **Messung:** 421 Schreibweisen im Original ausprobiert (`tests/amigabasic/syntax.py`, Ergebnisse in `original/syntax.out`). Der Parser nimmt an und lehnt ab wie das Original, bis auf 8 begründete Fälle (`KNOWN` in `syntax.py`).
- **Zeitpunkt der Fehler:** AmigaBASIC meldet vor dem Start nur unvollständige Blöcke, verschachtelte SUBs und `SHARED` außerhalb eines SUB. Syntaxfehler, fehlende Sprungziele (8) und SUBs (35) meldet es erst beim Ausführen der Zeile. Wir melden alles vorab. Ein Programm mit einem Fehler in einer nie erreichten Zeile wird deshalb abgelehnt, zum Beispiel `SaveILBM` von der Extras-Diskette (Zeile 159, `POKEW(a&)=b`, auch im Original Fehler 2). Offen für M3: im Interpreter wahlweise nur warnen.
- **Argumente von SUBs:** AmigaBASIC wandelt Zahlentypen nicht um. `s 1` für `SUB s(x)` ist „Type mismatch“, `s 1!` nicht. Gemeldet wird das im Dialekt `AMIGABASIC`, wenn der Typ sicher bekannt ist.
- **Präprozessor von ACE** (`#include`, `#define`, `\` am Zeilenende, `//`): nicht umgesetzt. `#`-Zeilen werden gelesen und übersprungen; unbekannte Namen gelten dann nicht als Fehler. Entscheidung vor M4. (Erledigt, siehe M4.)
- **Matrix:** `compat/matrix.csv`, ein Wort je Zeile. `syntax`: `measured` (das Original hat es ausgeführt), `demos` (nur in Programmen der Extras-Diskette gesehen), `ACE tests`, `unverified`. `run` ist bis M3 überall `open`. `make test-host` prüft, dass kein Wort fehlt.

## 2027-01-01 – M3: Interpreter
- **Zwischencode:** Stapelmaschine mit 32-Bit-Wörtern (`core/include/mb5_ops.def`). Werte auf dem Stapel kennen ihren Typ, weil `i%+1` je nach Wert INTEGER oder SINGLE ist.
- **Fehler erst beim Ausführen:** Im Interpreter zählen Syntaxfehler, fehlende Marken, unbekannte SUBs und falsche Typen erst, wenn die Zeile erreicht wird, wie im Original. Vor dem Start erscheint nur eine Warnung. Unvollständige Blöcke und doppelte Namen verhindern den Start. `mb5 --check` meldet weiter alles als Fehler. Grund: `SaveILBM` und andere alte Programme laufen so wie im Original. Leicht umkehrbar.
- **Referenz:** 12 Programme in `tests/run`, dazu 4 aus `tests/amigabasic`, Ausgaben des Originals in `tests/run/original`. `compare.py` enthält jede erlaubte Abweichung mit Begründung.
- **Absichtlich anders:**
  - `PUT` auf einen Satz weit hinter dem Dateiende landet im Original an der falschen Stelle und überschreibt dadurch Daten. Bei uns landet er, wo er hingehört; die Lücke wird mit Nullen gefüllt.
  - Ein Syntaxfehler mitten in `PRINT` bricht bei uns die ganze Anweisung ab. Das Original gibt den Teil davor noch aus.
  - `NEXT j` zu `FOR i` ist bei uns ein Syntaxfehler (2), im Original Fehler 1 beim Ausführen.
- **Direktmodus:** Zeilen mit Nummer ändern das Programm, alles andere läuft sofort. `DEF FN` geht dort nicht (Fehler 12, Nummer ungeprüft). Nach jeder Änderung am Programm sind die Variablen gelöscht.
- **Fehlertexte und Nummern:** bis 54 aus dem Handbuch, ab 55 aus der Fehlerliste im deutschen Buch „Amiga BASIC“ (Data Becker). 74 und der genaue Wortlaut sind nicht im Original gemessen.
- **Befehle am Programmtext** (`LIST`, `LLIST`, `DELETE`, `NEW`, `LOAD`, `MERGE`): gehen auch im Programm. `MERGE` beendet es, wie im Handbuch. `LOAD "x",R` lässt Dateien offen. Eine fehlende Zeile ist Fehler 5; das Handbuch sagt es nur für `DELETE`. Anders als das Original nimmt `MERGE` auch tokenisierte Dateien.
- **`CSRLIN`** zählt in der Shell die ausgegebenen Zeilen ab dem letzten `CLS` oder `LOCATE`. Ob das Fenster schon gerollt hat, weiß es nicht. Richtig wird das mit den eigenen Fenstern in M5.
- **Ungeprüft:** `SAVE …,P`, `DELETE` in `CHAIN MERGE`, das Aussehen der Ausgabe von `FILES`.
- **Matrix:** Spalten `interpreter` und `compiler` mit `compared` (Ausgabe gleich wie im Original), `tested` (eigener Test), `untested`, `open`. In `compiler` heißt `compared`: gleich wie im Interpreter; `no text`: geht nur mit dem Programmtext.
- **Mathematik auf dem Amiga:** `-lm` der Toolchain. Sie rechnet mit den mathieee-Bibliotheken des Systems. Unter AmigaOS 3.2 auf dem 68040 stand die FPU beim Programmstart auf SINGLE (FPCR `$40`, gemessen mit `tests/emu/fpcr.c`), `1#/3` war dadurch 0.3333333432674408. Vermutlich stellt das Öffnen von `mathieeesingbas.library` sie um. `sys_start()` in `runtime/amiga/sys.c` stellt sie auf DOUBLE (`$80`). Jede Laufzeit für kompilierte Programme (M4) muss das auch tun. vamos zeigt solche Fehler nicht.
- **Offen für M4:** Auf dem 68040 weicht `LOG(10#)` in der letzten Ziffer ab. Gleiche letzte Ziffern auf allen Prozessoren gibt es nur mit eigenen Routinen. (Erledigt, siehe M4.)

## 2027-01-01 – M4: Compiler
- **Eine Laufzeit:** Kompilierte Programme benutzen dieselben Routinen wie der Interpreter (`mb5_vm.c`). Der Zwischencode bleibt im Programm; zu jeder Operation gehört 68k-Code. Operationen ohne eigenen Code rufen `mb5_vm_step()` auf. So verhalten sich beide gleich, und der Optimierer kann Operation für Operation dazukommen (`core/include/mb5_native.h`).
- **Ohne Assembler und Linker:** Der Compiler schreibt Maschinencode direkt und hängt ihn als letzten Hunk an eine fertige Laufzeitdatei (`mb5rt.000`, `.020`, `.020fpu`, `.040fpu`, `.060fpu`). Anders als im Plan sind vasm und vlink dafür nicht nötig; es gibt keine neue Abhängigkeit, und der Compiler läuft allein auf dem Amiga.
- **Optimierer, Grundsatz:** Schneller Code bricht ab, bevor er eine Variable ändert, und macht im allgemeinen Code derselben Anweisung weiter (Überlauf, falscher Index, Division durch 0). Ergebnisse und Fehler bleiben so gleich wie mit `-O0`. Ausnahme: Wer mit `GOTO` in eine `FOR`-Schleife springt, deren Anfang nie lief, kann mit `-O1` eine andere Schrittweite sehen als mit `-O0`. Ctrl-C prüft `-O1` nur an Sprungzielen und in Schleifen.
- **Startprüfung:** Code für den 68000 (`start.s`, `cpu.c`) läuft vor der C-Bibliothek.
- **FPU:** `-m68040` und `-m68060` allein rechnen mit dieser Toolchain in Software. Erst `-m68881` dazu nutzt die FPU. `printf()` der C-Bibliothek bringt `fmovecr` und `fintrz` mit, die 68040 und 68060 emulieren; die Laufzeit benutzt es deshalb nicht.
- **Eigene mathematische Funktionen:** `SIN(i)*SQR(i)`, aufsummiert für 1 bis 3000, ergab auf dem emulierten 68040 2,2E38 statt 55,5. Die Werte kamen aus `mathieeedoubtrans.library`; ob die Bibliothek, 68040.library oder WinUAE schuld ist, ist nicht geklärt. `mb5_math.c` rechnet nur mit den Grundrechenarten und ist auf allen Prozessoren gleich. Die Konstanten stammen aus `tools/math-constants.py`, kein fremder Code. Preis: etwa 15 KB je Programm.
- **`RANDOMIZE TIMER`** ist eine eigene Form, wie im Handbuch (8-121). Als Ausdruck wäre `TIMER` ab 9:06 Uhr zu groß. Der genaue Startwert im Original ist ungeprüft.
- **`CHAIN` und `RUN "datei"`** in kompilierten Programmen starten ein anderes kompiliertes Programm. Gesucht wird der Name wie geschrieben, dann ohne die Endung: `CHAIN "teil2.bas"` findet `teil2`. Geladen wird nur der letzte Hunk der Datei, die Laufzeit bleibt im Speicher. `COMMON`, `ALL` und Zeilennummern gehen wie im Interpreter. Fehler 53: Datei fehlt. Fehler 73: kein kompiliertes Programm, andere Fassung des Compilers, Code für einen besseren Prozessor, oder `CHAIN MERGE` (das braucht den Programmtext). Vorläufig, von Michael noch nicht bestätigt.
- **Felder aus einem anderen Programm** können eine andere Untergrenze oder Dimension haben, als der schnelle Code annimmt. Solche Felder liegen nach `CHAIN` an einer Stelle, die nur der allgemeine Code findet (`hand_over()` in `mb5_vm.c`).
- **Kein -0:** Interpreter und alle Ziele liefern für Null immer +0. Sonst hinge das Vorzeichen vom Rechenweg ab.
- **DOUBLE ohne FPU:** Die C-Bibliothek nimmt dafür `mathieeedoubbas.library`. Auf dem emulierten A500 (Kickstart 47.115) waren Ergebnisse anders als mit FPU: 3 von 17 Prüfprogrammen wichen ab, `SIN` ab der achten Stelle, `1D308*10` meldete keinen Überlauf. `runtime/amiga/softd.S` und `soft.c` ersetzen die Bibliothek. Sie runden nach IEEE 754 und stimmen in 200.000 Zufallsrunden Bit für Bit mit dem PC überein (`tests/run/soft.sh`). vamos hatte den Fehler verdeckt, weil es auf der FPU des PC rechnet.
- **`locale.library`** wird nicht mehr gebraucht: `localtime()` der C-Bibliothek verlangte sie, auf einem A500 ohne Platte fehlt sie. Die Uhr kommt jetzt von `DateStamp()`.
- **Funktionen für SINGLE** rechnen zuerst mit kürzeren Reihen. Liegt das Ergebnis zu nahe an der Mitte zwischen zwei Zahlen, rechnet die lange Fassung nach. Die Ergebnisse sind dadurch gleich (`test_math.c`, je 1 Million Werte).
- **Präprozessor** (`core/src/mb5_pre.c`, Dialekte `ACE` und `MB5`): `#include`, `#define` auch mit Argumenten, `#undef`, `#ifdef`, `#ifndef`, `#else`, `#endif`, `\` am Zeilenende, `//`, verschachtelte Kommentare. Eigener Code nach der Beschreibung in `ace.txt`, nichts aus YAP. Optionen `-I VERZEICHNIS` und `-D NAME=WERT`; `mb5 --pre DATEI` zeigt das Ergebnis. Groß- und Kleinschreibung zählt bei `#define`, sonst stößt in `gels.h` `VSPRITE` mit `VSprite` zusammen. Meldungen nennen Datei und Zeile der Include-Datei. Vorläufig, von Michael noch nicht bestätigt.
- **Präprozessor gegen YAP** (ACE 3.0.1, 24 Probedateien auf dem emulierten 68040, 1.1.2027): 14 gleich, 10 anders. Absichtlich anders:
  - Ersetzte Texte werden noch einmal durchsucht (`#define two (ONE+1)` liefert `(1+1)`), und `#define` kann Argumente haben. YAP kann beides nicht.
  - `ONE%`, `ONE.a` und `a.ONE` bleiben stehen. YAP macht daraus `1%`, `1.a` und `a.1`.
  - In `REM` wird nichts ersetzt; `{ }` darf verschachtelt sein; `\` am Zeilenende verbindet Zeilen; Makronamen dürfen auf `$` enden.
  - Eine fehlende Datei und unbekannte `#`-Zeilen wie `#if` sind Fehler. YAP meldet die fehlende Datei nur und macht weiter.
- **Strichpunkt am Ende einer Zuweisung** (`x=x*2;`): ACE 3.0.1 nimmt ihn an (gemessen), ACEs eigene Datei `Julian.h` braucht ihn. Gilt nur im Dialekt `ACE`.
- **`ENDIF`, `ENDWHILE`, `SETXY`, `Class` als Name in `STRUCT`, `SUB LTRIM$`:** ACE 3.0.1 lehnt alles ab (gemessen). Beispiele aus dem ACE-Paket, die das benutzen, laufen dort auch nicht; wir lehnen sie ebenfalls ab. Über `intuition.h` stolpert ACE 3.0.1 also selbst.
- **Laufzeit für 68020 mit FPU:** wird ohne `fmovecr` und `fintrz` übersetzt (`-m68020-60`), weil 68040 und 68060 diese Befehle nur emulieren. Anlass: Auf dem emulierten 68040 lieferten `SQR(0#)` und Unterläufe -0 statt 0; auf dem 68030 nicht. Mit der neuen Fassung stimmen dort alle Vergleiche.

## 2027-01-01 – M5: Amiga-Befehle
- **`PEEK`, `POKE`, `VARPTR`, `SADD`:** `W` und `L` verlangen gerade Adressen, sonst Fehler 5. `POKE` nimmt 0 bis 255, sonst Fehler 5. `POKEW` nimmt -65536 bis 65535, darüber Fehler 6. Gemessen mit `tests/amigabasic/pokes.bas`; die untere Grenze von `POKEW` steht nur im Handbuch.
- **`SADD` auf einen Ausdruck** (`SADD(a$+CHR$(0))`): Die letzten 16 solchen Texte bleiben im Speicher. Das reicht für alle Argumente eines Systemaufrufs. Hinter jedem Text steht bei uns zusätzlich ein Nullbyte.
- **`VARPTR(x$)`** liefert die Adresse eines Zeigers auf unsere eigene Struktur, nicht den Deskriptor des Originals. Das Handbuch legt dessen Aufbau nicht fest.
- **Auf dem PC** gibt es diese Befehle nicht, weil Adressen dort nicht in LONG passen. `tests/run/memory.py` prüft deshalb auch den Interpreter in vamos.
- **Grafik am Original gemessen** (`tests/amigabasic/mkdraw.py` erzeugt `draw.bas`, Ergebnis `original/draw.out`, AmigaBASIC unter Kickstart 1.3): 62 Zeichnungen, mit `POINT` Punkt für Punkt ausgelesen. Das ist die Vorlage für den Bildvergleich. Was im Handbuch fehlt oder anders steht:
  - Kommazahlen als Koordinaten werden gerundet, nicht abgeschnitten, eine Hälfte zur geraden Zahl (`PSET (6.6,1.6)` setzt 7,2, `PSET (8.5,2.5)` setzt 8,2).
  - Eine Farbe über der höchsten oder -1 ist Fehler 5, und nichts wird gezeichnet. Danach ist Fenster 1 Ausgabefenster (siehe unten); deshalb war das Bild „PSET colours“ leer.
  - Winkel laufen gegen den Uhrzeigersinn, 0 liegt rechts. Ein Winkel über 2π ist Fehler 5, auch 6.283186. Negativer Radius und negatives Verhältnis: Fehler 5.
  - Bei einem Verhältnis über 1 gilt der Radius senkrecht, darunter waagerecht. Radius 0 setzt einen Punkt.
  - `PAINT` und `PSET STEP` danach: der letzte Punkt ist der Startpunkt von `PAINT`, bei `CIRCLE` der Mittelpunkt. `PAINT` außerhalb des Fensters tut nichts.
  - Das Flächenmuster gilt für `PAINT`, `AREAFILL` und `LINE …,bf`; die Lücken bekommen die Hintergrundfarbe. `CLS` und der frei werdende Bereich bei `SCROLL` bekommen die Hintergrundfarbe ohne Muster.
  - `GET` und `PUT` über den Rand des Fensters hinaus sind kein Fehler. Ein zu kleines Feld ist Fehler 5.
  - Ein zu großes `WINDOW` und `WINDOW OUTPUT` auf ein geschlossenes Fenster: Fehler 5.
- **Fenster, Bildschirme und Text am Original gemessen** (`tests/amigabasic/mkprobe.py` erzeugt die Programme, Ergebnisse `original/windows.out`, `text.out`, `objects.out`, `sound.out`; `events.out` ist unvollständig, das Programm blieb stehen):
  - Nach einem abgefangenen Fehler ist Fenster 1 das Ausgabefenster, auch wenn ein anderes aktiv ist.
  - Die Koordinaten von `WINDOW` nennen die Lage des äußeren Fensters und die Größe des inneren. Passt das äußere Fenster nicht auf den Bildschirm: Fehler 5. Ohne Angabe gilt die letzte Lage, auf einem anderen Bildschirm dessen ganze Fläche.
  - `SCREEN` mit Breite oder Höhe 0: Fehler 14. `PALETTE` über 1.0: Fehler 5.
  - `CHR$(13)` und `CHR$(10)` beginnen beide eine neue Zeile. `WIDTH 10` bricht auch mitten in einem Text um. Für Dateien ist das nicht gemessen, dort gilt es bei uns nicht.
  - `GET` lässt die Bits rechts vom Bild im Feld unverändert. `PUT` verknüpft ohne Angabe mit XOR.
- **Fenster auf der Workbench** (Vorgabe von Michael, 1.1.2027): Ohne `SCREEN` öffnen sich Fenster immer auf der Workbench, auch im RTG-Modus, mit Rahmen und Symbolen des laufenden AmigaOS. Den eigenen Bildschirm bei mehr als 256 Farben gibt es nicht mehr.
  - Die Farbnummern 0 bis 3 zeigen die Farben der laufenden Workbench. Mehr gibt es dort nicht, weil Felder für `GET` in alten Programmen nicht für mehr Farben reichen.
  - `PALETTE` ändert nur die Farben des eigenen Programms. Farbnummern ab 4 haben dort keine Wirkung.
  - Bei mehr als 256 Farben, nach `PALETTE` und mit den klassischen Farben zeichnet das Programm in einen eigenen Speicher mit 2 Ebenen (`runtime/amiga/shadow.c`). Was sich geändert hat, kommt 25-mal je Sekunde ins Fenster. Nur so arbeiten `POINT`, `GET`, `PUT` und `PAINT` auf HiColor und TrueColor.
  - Optionen für Interpreter und übersetzte Programme: `SetEnv MUIBasic5 "classic"` nimmt Blau, Weiß, Schwarz und Orange, `"rtg"` öffnet `SCREEN` auf der Grafikkarte, `"classic rtg"` beides. Später stellt das die IDE ein.
  - `SCREEN` öffnet ohne Option die Modi des Amiga, weil alte Programme auf die Bitebenen zugreifen. Gelingt das nicht, folgt ein Modus der Grafikkarte mit höchstens 256 Farben.
  - `WINDOW(8)` liefert den RastPort, in den gezeichnet wird. Zeigt ein Programm selbst auf `PEEKL(WINDOW(7)+50)`, umgeht es den eigenen Speicher, und das Ergebnis wird beim nächsten Zeichnen überschrieben.
- **Füllmuster:** graphics.library 47.10 mit Picasso96 2.300 zeichnet `AreaEnd` und `Flood` mit Muster in einem Fenster nicht, auf einem Bildschirm schon (gemessen 1.1.2027 auf dem Testsystem). Gemusterte Flächen entstehen deshalb in einer Kopie im Speicher.
- **Fenster vom Typ 16** bekommen kein `SUPER_BITMAP`, weil `GET` dort auf demselben System nur Nullen liefert. Abweichung: Was beim Verkleinern verschwindet, kommt beim Vergrößern nicht wieder.
- **Programmende:** Nach `END` bleibt das Bild stehen, bis eine Taste oder das Schließsymbol gedrückt wird. `SYSTEM` schließt sofort. Wer das letzte Fenster schließt, bricht das Programm ab. Ausgaben ohne Fenster gehen in die Shell (nicht gemessen).
- **Programme ohne Grafikbefehle** schreiben weiter in die Shell. Das Fenster öffnet sich nur, wenn im Programm ein Grafikbefehl steht.
- **Bekannte Abweichungen:** `WINDOW 2,,(0,20)-(617,206)` ist im Original Fehler 5, bei uns nicht, Grund unbekannt; `WINDOW(0)` nennt ein neues Fenster bei uns sofort, im Original manchmal erst später.
- **Rechteck mit Linienmuster** (`boxes.bas`): Jede Seite beginnt das Muster bei der doppelten Länge der schon gezeichneten Seiten. Damit sind alle 62 Zeichnungen gleich.
- **Ereignisse:** Geprüft wird zwischen zwei Anweisungen, nicht in einem `SUB` und nicht in einer Fehlerbehandlung. Zwischen zwei Aufrufen läuft mindestens eine Anweisung des Hauptprogramms. Abweichung: Dauert eine Routine länger als der Abstand von `ON TIMER`, kommt sie bei uns seltener (4 Aufrufe in 6,6 s, Original 15 in 22,1 s).
- **Geschlossenes Fenster:** `WINDOW OUTPUT` darauf ist erlaubt, `WINDOW(1)` nennt es, `WINDOW(7)` ist 0, Ausgaben verschwinden (gemessen). Ein Programm, das nach `WINDOW(7)` fragt, läuft weiter, wenn das letzte Fenster geschlossen wird; andere werden abgebrochen.
- **`STICK(0)`, `STICK(1)`, `STRIG(0)`, `STRIG(1)`** sind immer 0, weil der Anschluss der Maus dem System gehört.
- **Objekte** (`obj1.bas` bis `obj4.bas`, `runtime/src/mb5_object.c`): Sie bewegen sich zehnmal je Sekunde, erst Beschleunigung, dann Weg. Bei einer Kollision bleiben beide stehen, die Geschwindigkeit bleibt. Dieselben zwei stoßen erst wieder zusammen, wenn eines dazwischen etwas anderes getroffen hat. Abweichungen:
  - Negative Geschwindigkeiten, die kein Vielfaches von 10 sind, rechnen wir genau; das Original bleibt etwas zurück (-15 ergibt in 2 s -26 statt -30).
  - Sprites zeichnen wir wie Bobs mit den ähnlichsten Farben des Bildschirms. `POINT` sieht sie deshalb, im Original nicht.
- **`AREAFILL`** schneidet Formen 8 Punkte außerhalb des Fensters ab. `AreaEnd` schreibt sonst über das Ende seines Arbeitsspeichers und zerstört die Liste des freien Speichers (gefunden mit der Demo der Extras-Diskette).
- **`DoubleClick()`** ändert unter AmigaOS 3.2 offenbar d2 und d3; wir rufen es deshalb mit eigener Anweisung an den Compiler auf.
- **`SOUND` und `WAVE`** (`sound2.bas`): Frequenzen bis 32767 nimmt das Original an, auch 0 und negative; wir geben dann nichts aus. 14 Töne je Stimme werden vorgemerkt, der nächste wartet. Nach `SOUND WAIT` passen 12 Töne je Stimme, dann Fehler 14 (`held1.bas`). Solange ältere Töne klingen, wartet `SOUND` auch dann (`wait1.bas`); die Zeitpunkte sind bei uns nicht genau dieselben. Ist eine Stimme von einem anderen Programm belegt, bleibt sie stumm. Nach `END` klingen die Töne aus, `SYSTEM`, Fehler und Ctrl-C beenden sie sofort.
- **`LIBRARY` und `CALL` am Original gemessen** (`lib1.bas` bis `lib5.bas`, `mkprobe4.py`):
  - Fehlt die `.bmap`: Fehler 53. Mehr als 5 Bibliotheken: 67, dieselbe noch einmal zu öffnen ist erlaubt. Unbekannter Name nach `CALL`: 35, unbekannte oder noch nicht geöffnete Funktion: 5, nach `LIBRARY CLOSE`: 52.
  - Argumente müssen INTEGER oder LONG sein, sonst 13. Der Name darf kein INTEGER sein (`CALL Move%`: 13), `Move`, `Move#` und `Move&` gehen. Groß und klein ist gleich. Zu viele Argumente werden übergangen, zu wenige bringen das Original zum Stehen.
  - Ergebnis je nach Typ: `&` ganzes D0, `%` die unteren 16 Bit, ohne Zeichen und `!` die Bits von D0 als SINGLE, `#` D0 und D1 als DOUBLE. `$`: 13. Eine mit `DECLARE` genannte Funktion als Anweisung aufzurufen: 5.
  - Maschinencode: Adresse in einer Variablen `&`, `!` oder `#`, nicht `%` (13). Adresse 0: 35. Alle Argumente liegen als LONG auf dem Stack.
  - Umsetzung (`runtime/src/mb5_library.c`, `runtime/amiga/library.c`): Übersetzte Programme suchen die `.bmap` erst beim Lauf, wie das Original, im aktuellen Verzeichnis und in `LIBS:`, dazu in `ACEbmaps:` und `PROGDIR:bmaps/`. Abweichung: Zu wenige Argumente ergeben Fehler 5 statt eines Stillstands.
  - Dialekt ACE: Der Typ der Argumente wird wie dort nicht geprüft, Texte werden als Adresse übergeben, und die Funktionen der Standardbibliotheken gehen ohne `LIBRARY`. Nach `LIBRARY CLOSE` gibt es einen Fehler, ACE springt dann trotzdem in die Bibliothek.
  - Nach jedem Aufruf gilt der Inhalt aller Fenster als geändert, weil die Routine hineingezeichnet haben kann.
- **`SAY` und `TRANSLATE$` am Original gemessen** (`say1.bas`): Ergebnisse und Fehler sind bei uns gleich, geprüft mit `narrator.device` und `translator.library` von 1.3 unter OS 3.2. AmigaOS 3.2 liefert beide nicht mit. Fehlen sie, gibt es Fehler 5; wird er nicht abgefangen, nennt die Meldung die fehlende Datei.
- **Geräte in `OPEN` am Original gemessen** (`dev1.bas`, `dev2.bas`): `SCRN:`, `KYBD:`, `LPT1:`, `COM1:`. Was nach `COM1:` steht, muss stimmen, sonst 64; 110 Baud lehnt das Original trotz Handbuch ab. Ungeprüft: `LPT1:` am Original, Daten über eine echte Leitung.
- **`PALETTE`** rundet auf Sechzehntel, Halbe zur geraden Zahl, höchstens 15 (`pal1.bas`, 70 Farben gleich).
- **`PTAB`, `TAB`, `SPC`** (`ptab1.bas`, `tab1.bas`): Stehen sie am Ende von `PRINT`, beginnt keine neue Zeile. Im Dialekt ACE bleibt es bei der neuen Zeile (ungeprüft). `PTAB` gilt nur auf dem Bildschirm, in eine Datei ist es Fehler 5, außerhalb von `PRINT` Fehler 2.
- **`RANDOMIZE` ohne Wert** fragt wie das Original `Random Number Seed (-32768 to 32767)?`. Im Dialekt ACE nimmt es die Uhr.
- **`FRE(0)`** liefert im Dialekt AMIGABASIC höchstens 23656, wie das Original beim Start, nach `CLEAR ,n` höchstens n - 1344. Programme wie `ObjEdit` legen den Wert in INTEGER ab. Abweichung: Der Wert sinkt nicht, wenn Variablen dazukommen.
- **Ctrl-C:** Übersetzte Programme mit Fenstern prüfen vor jeder Anweisung auch das Signal der Fenster. Vorher ging ein Ctrl-C während `SLEEP` verloren, wenn das Programm keine Ereignisse benutzt.
- **Demo der Extras-Diskette:** Sie endet im Original nicht, wenn alle Fenster zu sind. `wins` ist in den SUBs lokal, dazu kommt der Tippfehler `winds`. Mit `DIM SHARED wins` und berichtigtem Namen endet sie (geprüft, Interpreter und 68040).
- **FD-Werkzeug:** `mb5 --bmap DATEI.fd [DATEI.bmap]` (`core/src/mb5_fd.c`), ohne zweiten Namen wird aus `exec_lib.fd` die Datei `exec.bmap` im aktuellen Verzeichnis. Die Namen `abs`, `close`, `exit`, `input`, `open`, `output`, `read`, `tan`, `translate`, `wait`, `write` bekommen wie bei `ConvertFD` ein `x` davor; in den FD-Dateien von 1.3 und 3.2 kollidieren keine weiteren mit AmigaBASIC. Routinen mit A5, A6 oder Registerpaaren werden ausgelassen und genannt.
  - Vergleich mit der Extras-Diskette: `dos.bmap` ist Byte für Byte gleich. In `exec.bmap` unterscheiden sich `FindSemaphore`, `AddSemaphore`, `RemSemaphore` (bei uns A1, dort A0), in `graphics.bmap` `CopySBitMap` (bei uns A0, dort A0 und A1). Unsere Werte stehen so in den FD-Dateien von 1.3 und 3.2; die alten `.bmap` stammen offenbar aus früheren FD-Dateien.

## 2027-01-01: Aufbau der Oberfläche (M6)
Vorläufig, von Michael noch nicht bestätigt.
- **Übersetzt wird mit dem Programm `mb5`**, das neben `MUIBasic5` liegt. Es läuft in einem eigenen Prozess; ein Absturz des Compilers nimmt so keinen ungesicherten Text mit, und das Fenster bleibt bedienbar. Die Meldungen kommen über die neue Option `mb5 --errors DATEI`.
- **„Programm starten“** übersetzt eine Kopie des Textes nach `T:`. Man muss vorher nicht speichern. „Kompilieren“ schreibt das Programm neben den Quelltext, ohne `.bas` oder `.b`; andere Namen bekommen `.exe`. Ersetzt werden nur Dateien, die schon ein Programm sind.
- **Tokenisierte Dateien** werden beim Öffnen zu lesbarem Text. Speichern fragt dann nach einem Namen, damit das Original nicht ohne Nachfrage ersetzt wird.
- **Dialekt:** `.b` ist ACE, alles andere AmigaBASIC; in den Voreinstellungen lässt er sich fest wählen.
- **Zusätzlich zu `GUI.md`:** Wiederherstellen, Weitersuchen, Direktmodus. Der GUI-Builder steht im Menü, ist aber abgeschaltet.
- **Toolbar** aus `Pixmap.mui` und eigenen Bildern (`tools/make_toolbar.py`), keine neue Abhängigkeit wie TheBar.
- **ARexx:** Kein Befehl außer `MENU` öffnet eine Rückfrage, damit Skripte nicht hängen bleiben.

## 2027-01-02: Debugger (M7)
Vorläufig, von Michael noch nicht bestätigt.
- **Das Programm läuft im Interpreter, als eigener Prozess** (`mb5 --debugger PORT --run`). Vor jeder Anweisung, an der es halten soll, schickt es eine Nachricht an den Port der Oberfläche und wartet auf die Antwort (`runtime/include/mb5_debug.h`). So bleibt die Oberfläche bedienbar, und ein hängendes Programm hält sie nicht auf. Auf dem PC geht dasselbe über Dateien, für die Tests.
- **Anhalten mit Ctrl-D**, nicht mit Ctrl-E: Dieses Signal weckt die Laufzeit für Fenster und Ereignisse. Im ersten Lauf blieb „Anhalten“ damit ohne Wirkung.
- **Haltepunkte gehören zum Text im Editor** und wandern mit ihrer Zeile. Gesetzt werden sie mit einem Klick auf die Zeilennummer oder mit Amiga+1. Sie werden nicht gespeichert. Auf einer Zeile ohne Anweisung gilt die nächste mit einer Anweisung.
- **Ohne Haltepunkt im gestarteten Text** hält das Programm vor der ersten Anweisung, sonst läuft es bis zum Haltepunkt.
- **Zeilennummern:** `NEXT` und `END SUB` haben jetzt ihre eigene Zeile. Das gilt auch für Fehlermeldungen; vorher nannten sie bei `NEXT` die Zeile von `FOR`.
- **`TRON`** zeigt im Debugger die laufende Zeile. Ohne Debugger hat es keine Wirkung.
- **Wörter aus ACE als Grundlage für den QBasic-Umwandler:** `CONST`, `EXIT FOR/WHILE/REPEAT`, `REPEAT … UNTIL`, `CASE … END CASE` und Variablen mit vorangestelltem Typ (`SHORTINT`, `LONGINT`, `SINGLE`, `STRING`) laufen in Interpreter und Compiler (`tests/run/blocks.b`).
- **SUB-Argumente:** Im Dialekt ACE werden sie in den Typ des Parameters umgewandelt und als Wert übergeben, wie es `ace.txt` beschreibt. Im Dialekt MB5 werden sie umgewandelt, passt der Typ, kann die SUB die Variable wie in AmigaBASIC ändern. Im Dialekt AMIGABASIC bleibt es beim gemessenen Fehler 13.
- **Abweichung von ACE:** `SIZE` hinter `STRING` hat keine Wirkung, unsere Texte wachsen mit. `STRING … ADDRESS` fehlt noch.

## 2027-01-02: Sprachelemente aus QBasic im Dialekt MB5
Vorläufig, Michaels Antwort steht noch aus. Jedes Sprachelement hat einen eigenen Commit.
- **`DO … LOOP` mit `WHILE` oder `UNTIL` an beiden Enden, `EXIT DO`, `SELECT CASE`** gibt es nur im Dialekt MB5. In AMIGABASIC und ACE sind `DO`, `LOOP`, `SELECT` und `TYPE` keine Wörter und dürfen Namen sein.
- **Grund:** Umgewandelte Programme bleiben so lesbar. Umgeschrieben in `WHILE` und `GOTO` erkennt der Autor sein Programm nicht wieder.
- `SELECT CASE` rechnet den Wert einmal aus; der erste passende Fall zählt. Zahlen, die keine einfache Variable sind, werden als DOUBLE verglichen.
- **`TYPE … END TYPE`, `AS Typ`, `STRING * n`, `DIM a(1 TO n)`** (nur MB5): Der Parser löst jeden Verbund in einzelne Variablen auf, aus `DIM bar(9) AS Place` werden `bar.x(9)` und `bar.y(9)`. Zuweisung, `SWAP`, `LEN`, `ERASE`, `LBOUND`/`UBOUND` und SUB-Argumente gehen mit ganzen Verbunden.
  - Abweichungen von QBasic: Ein Text mit fester Länge ist leer, solange nichts zugewiesen wurde (dort CHR$(0)). Ein Verbund liegt nicht zusammenhängend im Speicher; `GET #` und `PUT #` mit Verbunden fehlen noch.
- **`FUNCTION … END FUNCTION`** (nur MB5) und SUBs mit Ergebnis wie in ACE. In MB5 kann auch eine Funktion ihre Argumente ändern, wie in QBasic; `(x)` verhindert das.
- **SUBs dürfen sich in MB5 und ACE selbst aufrufen**, ihre Variablen sind bei jedem Aufruf neu. Mit `STATIC` behalten sie in MB5 ihre Werte; ACE beachtet `STATIC` laut `ref.txt` nicht. Im Dialekt AMIGABASIC bleibt alles wie gemessen: Werte bleiben erhalten, ein zweiter Aufruf ist Fehler 36.
  - Umsetzung: Ruft sich eine SUB selbst auf, legt die Laufzeit ihre Variablen beiseite und holt sie danach zurück. Zeiger darauf ziehen mit um. Nur dieser Fall kostet Zeit, übersetzte Programme greifen weiter direkt auf die Variablen zu. Höchstens 20000 Aufrufe ineinander, sonst Fehler 7.
- **`CONST` in einer SUB** gilt in MB5 nur dort.

## 2027-01-02: QBasic-Umwandler (Spracherweiterungen von Michael am selben Tag bestätigt)
- **Wenig umschreiben, viel verstehen.** Der Dialekt MB5 kann fast die ganze Sprache von QBasic. `mb5 --qbasic ALT NEU` (`core/src/mb5_qbasic.c`) setzt deshalb nur `REM $DIALECT MB5` und `SCREEN 0` davor, benennt Namen um, die in MUIBasic5 reserviert sind, setzt `CALL` hinter `THEN` und `ELSE` ein und lässt Zugriffe auf PC-Hardware weg (`DEF SEG`, `POKE`, `OUT`; `PEEK` und `INP` werden 0). Zu jeder Änderung gibt es eine Meldung mit Zeile. Ein vorhandenes Programm überschreibt er nicht.
- **Bildschirm des PC:** `SCREEN` mit ein bis vier Zahlen schaltet ihn in MB5 ein. AmigaBASIC verlangt dort fünf, es gibt also keinen Konflikt. Zeichen sind die der Codeseite 437, `INKEY$` liefert für Sondertasten zwei Zeichen, `WIDTH 80,43` stellt Zeilen ein, `LOCATE` hinter der letzten Zeile ist Fehler 5.
  - Die Logik steht ohne AmigaOS-Aufrufe in `runtime/src/mb5_pc.c`. Auf dem PC wird am Programmende gedruckt, was auf dem Bildschirm steht; das prüfen die Tests.
  - Buchstaben kommen aus topaz, Rahmen werden berechnet, die übrigen Zeichen sind selbst gezeichnet.
  - Auflösung: erst Amiga-Modi (mehr als 256 Zeilen mit Interlace), sonst die Grafikkarte, sonst ein Screenmode-Requester. `SetEnv MUIBasic5 rtg` nimmt zuerst die Grafikkarte, `ask` fragt immer.
- **`SOUND`** wartet dort wie auf dem PC, bis der vorige Ton zu Ende ist. Viele Programme nutzen das als Pause. Über 15 kHz und bei Frequenz 0 bleibt es still; 0 steht nicht in der Dokumentation, aber `SORTDEMO.BAS` benutzt es.
- **`REM $DIALECT MB5`** (auch `ACE`, `AMIGABASIC`) in einer der ersten zehn Zeilen legt den Dialekt eines Programms fest. Für AmigaBASIC ist das ein Kommentar.
- **`DIM` mit festen Grenzen in einer `SUB … STATIC`** ist in MB5 beim zweiten Aufruf kein Fehler, das Feld behält seine Werte (wie in QBasic). `REDIM` legt ein Feld neu an.
- **`PLAY`** rechnet `runtime/src/mb5_play.c` in Töne um. Regeln aus den QBasic-Büchern; ungeprüft ist die Stimmung (hier hat das A der Oktave 2 440 Hz, damit beginnt Oktave 3 mit 523 Hz). Im Hintergrund (`MB`) warten bis zu 64 Töne und Pausen, sonst wie bei `SOUND` höchstens 14.
- **Leere Schleifen** (`FOR i = 1 TO 1000: NEXT i`) macht der Umwandler zu Pausen, 10000 Durchläufe sind eine Sekunde. Grund: Alte Spiele messen damit die Geschwindigkeit des PC. `NIBBLES.BAS` teilt durch diese Zeit und endet auf schnellen Rechnern sonst mit Fehler 11.
- **`SLEEP FOR`** aus ACE wartet jetzt wirklich so lange. Vorher fiel die Zahl weg. Kurze Pausen werden zusammengezählt, weil die Uhr des Amiga nur 50 Schritte je Sekunde hat.
- **Grafik des PC** (`runtime/src/mb5_pcdraw.c`): Nach `SCREEN` 1 bis 13 zeichnen `PSET`, `LINE`, `CIRCLE`, `PAINT`, `GET`, `PUT`, `POINT` und `PALETTE` wie in QBasic, in `SCREEN 0` sind sie Fehler 5. `PALETTE` mit vier Zahlen bleibt der Befehl von AmigaBASIC.
  - Bilder liegen im Feld wie auf dem PC (Breite in Bits, Höhe, je Zeile eine Ebene nach der anderen, niedrigstes Byte zuerst). Sonst wären Bilder aus `DATA` falsch.
  - Ein negatives Seitenverhältnis bei `CIRCLE` gilt ohne Vorzeichen (ungeprüft, `GORILLA.BAS` benutzt -1.57).
  - Auf dem PC zeichnet die Laufzeit in den Speicher. Mit `MB5_PICTURE=datei` schreibt sie das letzte Bild als PPM.
- **`TIMER`** lässt sich auf dem DOS-Bildschirm höchstens 1000-mal je Sekunde abfragen. `GORILLA.BAS` zählt damit die Geschwindigkeit des Rechners und wartet auf schnelleren länger; mit 1000 stimmt sein Tempo.
- **`DEF FNa` in ACE und MB5:** `FNa` ist dort ein Name, damit Variablen `fname$` heißen dürfen. Er ist die Funktion, wenn es `DEF FNa` oder `DEF FN a` gibt. In AmigaBASIC ist `FNa` immer `FN a`.
- **`LTRIM$`, `RTRIM$`, `TRIM$`** entfernen Leerzeichen und Tabulatoren, wie die ACE-Dokumentation sagt.
- **`VIEW`, `WINDOW`, `PMAP`, `POINT(n)`, `DRAW`** (`runtime/src/mb5_pcdraw.c`), nur im Dialekt MB5 und nur nach `SCREEN` 1 bis 13; `DRAW` und `PMAP` sind dort neue Wörter. Vorläufig wie die anderen Wörter aus QBasic, bis Michael zugestimmt hat. Belegt aus dem Handbuch von QuickBASIC 4.5, Kapitel 5.5 bis 5.10.
  - `WINDOW` ohne Nummer ist das von QBasic, mit Nummer weiter das Fenster des Amiga.
  - Ungeprüft: Der Rahmen von `VIEW` liegt einen Punkt außerhalb; `DRAW` gleicht beim Drehen aus, dass die Punkte nicht quadratisch sind; nach `VIEW` und `WINDOW` bleibt der letzte Punkt an seiner Stelle auf dem Bildschirm; nach `CLS` ist er in der Mitte.
  - Farbe, Größe und Drehung von `DRAW` gelten für das nächste `DRAW` weiter, die Farbe bis zum nächsten `COLOR`.
- **Füllen mit Muster oder in `VIEW`** rechnet die Laufzeit selbst und braucht dafür gut ein Byte je Punkt. Sonst füllt auf dem Amiga weiter `Flood()`.
- **`LINE` mit Linienmuster** geht im Dialekt MB5 auch in einem Fenster des Amiga (übersetzt, nicht getestet).

## 2. Januar 2027: Zahlen und Texte in ACE und MB5
- `MOD` und `NOT` nehmen in den Dialekten ACE und MB5 auch LONG. Das Original meldet dort Fehler 6 (gemessen); im Dialekt AMIGABASIC bleibt es dabei. Grund: Testprogramme von ACE und QBasic brauchen es.
- `&H` mit mehr als vier Stellen ist in ACE und MB5 ein LONG, `&HFFFF` bleibt -1, `&H0000FFFF` ist 65535. In MB5 macht ein `&` dahinter wie in QBasic immer einen LONG. Was ACE bei `&HFFFF` liefert, ist ungeprüft.
- `RINSTR` mit einem Anfang unter 1 ergibt 0 statt eines Fehlers, damit eine Suchschleife rückwärts von selbst endet. Ungeprüft an ACE.
- `REPEAT$` und `REPLACE$` sind nicht wie in ACE auf 1023 Zeichen begrenzt, sondern wie alle Texte auf 32767 (Fehler 15).
- `SIZEOF(STRING)` ist 1024 wie die Textgröße von ACE, obwohl unsere Texte keine feste Größe haben.

## 2. Januar 2027: Strukturen und Speicher
- Eine Strukturvariable ist wie in ACE eine Adresse in einem LONG. Ohne `*` bekommt sie beim ersten Ausführen von `DECLARE STRUCT` Speicher mit Nullen, in einer SUB einen für alle Aufrufe.
- Die Felder liegen wie in ACE ohne Lücken hintereinander. Ungerade Adressen gehen bei uns auch auf dem 68000, sie werden byteweise gelesen. `SINGLE` ist IEEE, nicht FFP wie bei ACE; das fällt nur auf, wenn eine Bibliothek FFP erwartet.
- Strenger als ACE: Ein Zeiger mit 0 ist Fehler 5, ein Index außerhalb von `SIZE` Fehler 9 (nicht bei `SIZE 1`, das steht am Ende einer Struktur oft für beliebig viele), ein zu langer Text wird gekürzt, `FREE` mit einer fremden Adresse ist Fehler 5.
- Der Interpreter auf dem PC hat für solchen Speicher eigene Nummern als Adressen, damit dieselben Tests dort laufen.

## 2. Januar 2027: Klassen, Methoden und Zeiger auf SUBs
- Ein Objekt beginnt wie in ACE mit der Adresse einer Beschreibung: FNV-1a des Namens in Großbuchstaben, dann die Beschreibung der erweiterten Klasse. Die ACE-Tests lesen beides mit `PEEKL`. Auch Klassen in Klassen und Strukturen bekommen ihre Beschreibung.
- Passt keine `METHOD`, endet das Programm wie dokumentiert mit `NO APPLICABLE METHOD`. Bei einem Platz in der Liste zählt die nächste erweiterte Klasse, bei mehreren nur genaue Treffer.
- `@Sub` und `BIND` liefern die Adresse eines Blocks, den nur `INVOKE` versteht, keinen Maschinencode. Für Hooks und Tasks des Systems braucht es `CALLBACK` und `TASKPROC`, die noch fehlen.
- `INVOKE` prüft mehr als ACE: fremde Adresse Fehler 5, falsche Zahl von Werten Fehler 37. Zahlen werden in den Typ des Parameters umgewandelt. `INVOKABLE` ist erlaubt, aber nicht nötig.

## 2027-01-02: Aussehen, „Neu“ und QuickBASIC in der Oberfläche
- **Syntaxfarben** stehen in unseren Voreinstellungen, weil MUI dafür keine Seite hat. MUI speichert Poppen-Objekte nicht über `MUIA_ObjectID`; die `MUI_PenSpec` stehen deshalb als Buchstaben in unsichtbaren Textfeldern. `MUI_ObtainPen()` liefert auch gute Werte unter 0, nur -1 ist ein Fehler.
- **Wort unter der Maus:** Ein Zeitgeber von MUI fragt alle 200 ms nach dem Mauszeiger, aber nur im sichtbaren Editor und im aktiven Fenster. Mausereignisse gehen nicht, weil TextEditor.mcc sie nur an sich selbst meldet.
- **Dialekt eines neuen Programms** steht als `REM $DIALECT` im Text. So gilt er auch in der Shell, und es braucht keine zweite Datei.
- **`REM $DIALECT QBASIC`** (Michael: „ja, einverstanden“): Ein solcher Text bleibt, wie er ist. `mb5` wandelt ihn beim Laden um (`mb5_qbasic_lines()`): Jede Zeile behält ihre Nummer, die Zeile mit `REM $DIALECT` wird zu `SCREEN 0`. Die Zeile gilt auch dann, wenn `--dialect` etwas anderes sagt. Die Shell meldet die Änderungen nicht, `mb5 --qbasic` zeigt sie.

## 2027-01-02: Texte und Felder im Speicher (ACE)
- Unsere Texte sind beliebig lang und wandern im Speicher. ACE gibt jedem Text festen Platz, und Programme übergeben dessen Adresse an das System. Deshalb liegt ein Text fest im Speicher, mit einer Null am Ende, wenn er mit `ADDRESS` angelegt ist oder das Programm seine Adresse will: `@a$`, in ACE auch `VARPTR(a$)` und `SADD(a$)`. Er fasst dann `SIZE` oder 1024 Bytes. Alle anderen Texte bleiben, wie sie sind; `SIZE` schneidet sie ab.
- In einer SUB hat ein solcher Text für alle Aufrufe denselben Platz und ist bei jedem Aufruf leer.
- `DIM a(n) ADDRESS x` legt ein Feld über vorhandenen Speicher, auch mehrmals hintereinander an verschiedene Stellen. Die Grenzen werden geprüft, der Speicher nicht.
- In ACE läuft bei Feldern mit mehreren Dimensionen der letzte Index am schnellsten, in AmigaBASIC und MB5 der erste. Die Indexe werden in ACE deshalb von hinten nach vorn ausgerechnet.
- `INPUT`, `READ`, `SWAP` und andere gehen jetzt auch mit Teilen von Strukturen (`READ r->name`).
- Geht nicht: Textfelder mit `ADDRESS` und mehreren Dimensionen, `FIELD` mit solchen Texten, `@a$(i)` zum Beschreiben eines gewöhnlichen Textfelds. Der Debugger zeigt solche Texte noch nicht.

## 2027-01-02: Fehler, Ereignisse und Kanäle wie in ACE
- In ACE läuft ein Programm nach einem Fehler bei Dateien, seriellem Anschluss, Nachrichten, Bildschirm oder Fenster weiter und fragt `ERR` ab; das Lesen setzt `ERR` auf 0. Bei uns gilt das nur, wenn ein ACE-Programm `ERR` oder `HANDLE()` benutzt oder wenn es (auch in MB5) `ERROR ON` enthält. Sonst endet es wie bisher mit einer Meldung, statt unbemerkt weiterzurechnen. Programme mit `RESUME` behalten die Art von AmigaBASIC. Rechenfehler und falsche Werte beenden das Programm immer. `ERR` liefert für Dateien die Nummern von AmigaDOS (205 statt 53).
- `ON … GOTO` räumt offene `GOSUB` und SUBs ab. Wie in ACE wirkt es nur zwischen `… ON` und der Marke, sonst würde die Routine sich selbst unterbrechen. `ON … CALL` ruft eine SUB ohne Parameter.
- Mit `WINDOW ON` meldet das Schließsymbol nur noch das Ereignis, das Programm schließt das Fenster selbst. Ohne `WINDOW ON` bleibt es wie bisher.
- `MESSAGE` schickt eine gewöhnliche Exec-Nachricht mit Länge, Text und 0 am Ende über einen öffentlichen Port. Der Aufbau ist unser eigener. Ob Programme, die mit ACE übersetzt wurden, ihn verstehen, ist ungeprüft.
- `OPTION DIALECT` wirkt wie `REM $DIALECT`: in einer der ersten zehn Zeilen, am Zeilenanfang.

## 2027-01-02: CALLBACK und TASKPROC
- `@Name` liefert bei einer solchen SUB echten 68k-Code: Er sichert alle Register außer D0 und ruft den Interpreter oder die Laufzeit wieder auf. Der Wert der SUB ist immer LONG. Ruft ein fremder Task einen Hook auf, kommt 0 zurück, und die SUB läuft nicht.
- Ein Programm ist für einen Task gebaut: Texte, Speicherverwaltung und Zwischenwerte vertragen keine zwei zugleich. Deshalb ist immer nur ein Task im Programm. Wer warten muss, schickt dem anderen Strg-E, wie Fenster und Zeitgeber; spätestens nach einem Bild (1/50 s) wird gewechselt. In Bibliotheken und bei `SLEEP` läuft der andere weiter. Bei Routinen von Exec nicht, damit `Forbid()` und `RemTask()` wirken; Ausnahmen sind `Wait`, `WaitPort`, `DoIO`, `WaitIO`, `ObtainSemaphore`.
- Jeder Task bekommt 16 KByte eigenen Stack, denn ACE-Programme geben ihm oft nur 4 KByte. In einem Task sind `PRINT`, Dateien und Fenster Fehler 73, in ACE stürzen sie ab. Ein Fehler im Task beendet das Programm mit seiner Zeile.
- Am Programmende werden übrig gebliebene Tasks entfernt. Ein Task, der gestartet wurde, aber noch nie gelaufen ist, wird dabei nicht erkannt.

## 2027-01-02: Bildschirme und Fenster im Dialekt ACE
- Nur in ACE: neun Bildschirme, Arten 5 bis 13, Fenstertyp 32. In AmigaBASIC und MB5 bleiben die Grenzen des Originals (vier Bildschirme, Arten 1 bis 4).
- In ACE gehört der Rahmen zum Rechteck von `WINDOW`, es darf also so groß sein wie der Bildschirm. Der Inhalt ist kleiner als das Rechteck; in AmigaBASIC ist er so groß wie angegeben.
- Art 13 sucht die Grafikkarte über graphics.library, ohne Picasso96.library zu öffnen. Modi einer Grafikkarte erkennt sie am Kennzeichen `DIPF_IS_FOREIGN` oder an einer Modusnummer ab $10000000 (Picasso96, gemessen). Bei mehr als 256 Farben zeichnen Programme mit 256 Stiften, `COLOR r,g,b` holt den passenden.

## 2027-01-02: Schalter und Requester im Dialekt ACE
- Die fünf alten Arten sind Gadgets von Intuition, die mit `_KIND` kommen aus gadtools.library. Wie in ACE benutzt ein Programm nur die einen oder die anderen.
- Jeder GadTools-Schalter hat eine eigene Liste, damit er sich einzeln schließen lässt. `RemoveGList()` setzt am Ende der entfernten Liste entgegen der Beschreibung keine 0 (gemessen, intuition.library 47); ohne unsere eigene 0 gab `FreeGadgets()` die Nachbarn mit frei, und das Programm stürzte ab. Geschlossene Schalter werden erst freigegeben, wenn das Fenster keine anderen mehr hat, weil GadTools sich den zuletzt benutzten merken kann.
- Nach dem ersten `GADGET WAIT` ist das Schließsymbol das Ereignis 256 und schließt das Fenster nicht mehr selbst.
- Bei Schiebern mit Zahl bekommt die Beschriftung Leerzeichen angehängt, sonst schreibt GadTools die Zahl darüber. Endet sie schon mit einem Leerzeichen, bleibt sie, wie sie ist.
- Leere Texte am Ende eines Felds zählen bei `..._Labels` nicht mit, `DIM a$(3)` hat ja vier.
- `INPUTBOX` ohne gültige Zahl liefert 0; ein vorgegebener Text steht im Feld und gilt, wenn man ihn so lässt.

## 2027-01-02: `SAYSAVE` im Dialekt MB5
- Wunsch von Michael, Schreibweise von ihm bestätigt: `SAYSAVE Lautschrift$[, Name$][, Feld%]` schreibt `Name.8svx` und `Name.wav`, ohne Namen fragt ein Dateirequester. Das Feld ist dasselbe wie bei `SAY`. Endet der Name schon auf `.8svx` oder `.wav`, fällt diese Endung weg. Abbrechen im Requester schreibt nichts und ist kein Fehler.
- `narrator.device` schreibt Stücke von 512 Bytes an `audio.device`, für links und rechts dieselben (gemessen mit 1.3, `tests/emu/saytap.c`). Während `SAYSAVE` ersetzt `SetFunction()` dort `BeginIO()`: Die Stücke der Task „narrator.device“ werden kopiert und sofort beantwortet, alles andere geht weiter an das Original. Darum ist nichts zu hören und es dauert nur so lange wie das Rechnen; die Abtastwerte sind dieselben wie beim Sprechen (gemessen).
- Die Dateien sind mono mit 8 Bits. Die Rate kommt aus der Periode, aus 22200 werden so 22030. Die Lautstärke aus dem Feld steckt in den Abtastwerten.

## 2027-01-02: IDE und mb5 auch für 68040 und 68060
- Wunsch von Michael. Eine Fassung für beide Prozessoren: gcc mit `-m68020-60 -m68881`. Mit `-m68040` kommen Multiplikationen mit 64 Bits heraus, mit `-m68060` `fintrz`; der jeweils andere Prozessor emuliert sie nur (Disassemblat der eigenen Programme gezählt). In der C-Bibliothek bleiben einzelne solche Befehle in Routinen für Gleitkomma, die wir nicht benutzen.
- Mit FPU, weil der Interpreter damit bei Kommazahlen gut 1,6-mal so schnell ist (gemessen). Ohne FPU brachte die Anpassung an den 68040 nichts Messbares, `-O3` ebenso wenig. Ein 68LC040 oder 68LC060 nimmt deshalb die normale Fassung.
- Alle vier Programme prüfen vor dem Start der C-Bibliothek den Prozessor wie die kompilierten Programme (`runtime/amiga/cpu.c`) und enden mit einer Meldung und Code 20.
- `MUIBasic5'040` startet `mb5'040`, und `mb5`, wenn es das nicht gibt. Die Laufzeitdateien `mb5rt.*` sind für beide dieselben.
- Sprünge nach vorn schätzt der Codegenerator jetzt aus den Plätzen des letzten Durchgangs minus der Verschiebung bis hierher. Fertig ist er wie bisher erst, wenn sich kein Platz mehr ändert; dann ist die Verschiebung überall 0.

## 2027-01-02: GUI-Builder (M8)
- Eigenes Textformat `.mbgui` statt Code als Quelle: Der Builder liest das Programm nie zurück, er erneuert nur den markierten Teil. So kann eigener Code die Oberfläche nicht beschädigen und umgekehrt.
- Die Vorschau baut dieselben MUI-Objekte in C (`ide/src/preview.c`) wie das Programm in BASIC (`core/src/mb5_guibas.c`). Wer das eine ändert, ändert das andere mit.
- Das Programm enthält seine Hilfsroutinen selbst; die nötigen Routinen von MUI, Intuition und Utility kennt die Laufzeit ohne `.bmap`.
- „Programm“ schreibt nur die `.mbgui`, der BASIC-Text kommt ungespeichert in ein Register.

## 2027-01-02: ASSEM, EXTERNAL und Objektdateien
- Auftrag von Michael („ja, mache weiter wie vorgeschlagen“): eigener kleiner Assembler (`core/src/mb5_asm.c`) und eigenes Einbinden von Objektdateien (`core/src/mb5_hunk.c`), keine fremden Werkzeuge. Der Assembler kennt 68000 bis 68060 und FPU, keine Makros. Verglichen mit vasm: 2458 Zeilen gleich.
- Aller Maschinencode eines Programms wird beim Übersetzen zu einem Block mit Speicher für die Variablen, die er beim Namen kennt. Interpreter und kompilierte Programme laden denselben Block. Braucht ein Teil Chip-RAM, liegt der ganze Block dort.
- `REM #using datei` bindet Objektdateien und Bibliotheken ein, aus dem aktuellen Verzeichnis oder dem des Programms. Die Zeile wirkt überall im Programm, in `#include`-Dateien nicht. Aus Bibliotheken kommen nur die nötigen Teile; sie müssen hinter der Datei stehen, die sie braucht. Module aus ACE-Code (`submods/*.o`) brauchen die Laufzeit von ACE und gehen nicht.
- Variablen für `ASSEM`: Das Original legt sie ab `-4(a4)` in der Reihenfolge ihres ersten Vorkommens ab, in einer SUB ab `-4(a5)` erst die Parameter (gemessen). Bei uns liegen sie woanders. Vor dem Aufruf kommen Kopien in einen solchen Rahmen, danach gehen sie zurück, aber nur, wenn der Text `a4` oder `a5` nennt. Plätze, die ACE dazwischen für Zwischenwerte vergibt, zählen wir nicht mit. Sicherer sind `GLOBAL`-Variablen, im Maschinencode `_name`.
- Texte sehen `ASSEM` und `GLOBAL` als Zeiger auf einen Puffer von 1024 Bytes (bei `GLOBAL` im Original noch ungeprüft). Ein `EXTERNAL`-Text ist wie in der Beschreibung von ACE ein Feld von Zeichen.
- Der Debugger zeigt bei Variablen, die im Block liegen, noch nicht ihren Wert von dort. `CLEAR` und `RUN` löschen sie nicht.
- Zeilen zwischen `ASSEM` und `END ASSEM` lässt der Präprozessor, wie sie sind: `'` und `{` haben dort eine andere Bedeutung.
- `_LVOForbid`, `_LVOPermit`, `_AbsExecBase`, `_SysBase`, `_DOSBase`, `_GfxBase`, `_IntuitionBase`, `_stdout`, `_strcpy`, `_strncpy` und `lmulu` sind ohne Datei da (eigener Code). Alles andere kommt aus einer `amiga.lib`, die wir nicht mitliefern.
- `ASSEM` in der Direktzeile geht nicht. Auf einem PC gibt es Fehler 73, weil der Prozessor fehlt.

## 2027-01-02: Handbuch (M9)
- Der Text steht in zwei einfachen Textdateien, `tools/make_guide.py` macht daraus AmigaGuide. Die Seiten der Befehle kommen aus `ide/help/commands.*`, die Fehlernummern aus der Laufzeit, damit nichts doppelt gepflegt wird.
- Die fertigen `.guide` liegen im Repo, zum Übersetzen auf Michaels Rechner braucht es also kein Python. Zeilen sind fest umbrochen, damit es nicht auf `@wordwrap` ankommt.
