# Oberfläche der IDE

Vorgabe von Michael vom 1.1.2027 (Skizze und Nachricht). Gebaut wird die IDE in M6, der GUI-Builder in M8.

## Allgemein
- Deutsch und Englisch lokalisiert
- Der Editor öffnet sich als Register (Tab) im Hauptfenster
- Alle Menüpunkte haben amigatypische Tastenkürzel
- Statusleiste und Toolbar

## Menüs
| Menü | Punkt | Wirkung |
|---|---|---|
| **Project** | New... | Untermenü: Programm für AmigaOS 2.x oder AmigaOS 3.x; danach fragt ein Fenster nach der Sprache (siehe unten) |
| | Open... | vorhandenen Quellcode öffnen |
| | Save... | Code im aktiven Editor speichern |
| | Save as... | Code im aktiven Editor unter neuem Namen speichern |
| | Quit | beenden, mit Rückfrage und Hinweis auf ungespeicherte Dateien |
| **Edit** | Undo, Cut, Copy, Paste, Find, Replace, Go to line | Rückgängig, Ausschneiden, Kopieren, Einfügen, Suchen, Ersetzen, Gehe zu Zeile |
| **Build** | Run Program | kompilieren und starten |
| | Compile (MC68000), (MC68020), (MC68030), (MC68040), (MC68060) | genau einer ist mit Häkchen gewählt (Mutual Exclude); übersetzt optimiert für diesen Prozessor |
| | Use FPU | Häkchen „FPU verwenden“, unter den Prozessoren |
| | Run in Debugger | im Debugger starten |
| | Breakpoint on/off | Haltepunkt in der Zeile des Cursors; zusätzlich zu Michaels Vorgabe |
| **Tools** | FDConvert | FD-Dateien in `.bmap` umwandeln |
| | Convert QBasic program... | Programm für QBasic wird ein neuer Text, die alte Datei bleibt; Änderungen stehen in den Meldungen |
| | MUI GUI-Builder | Fenster mit Baum, Eigenschaften und Vorschau, erzeugt ein Programm (`GUIBUILDER.md`) |
| | ReAction GUI-Builder | kommt später |
| | GadTools GUI-Builder | kommt später |
| **Prefs** | Preferences | eigenes Fenster: Angaben zum Programmersteller, Standard-Projektpfad, bevorzugte Zielplattform, Optimierung |
| | Save Prefs | Einstellungen global speichern |
| | Save Prefs as... | als `.prefs`-Datei mit eigenem Namen speichern |
| | Load Prefs... | `.prefs`-Datei laden und anwenden |
| | MUI Prefs... | MUI-Einstellungen öffnen |
| **Help** | Manual... („Handbuch“) | an erster Stelle; öffnet das Handbuch als AmigaGuide-Datei, standardmäßig mit MultiView. Deutsch oder englisch, je nach Sprache der Oberfläche. |
| | Commands... | scrollbare Liste aller Befehle; ein Klick öffnet ein Fenster mit Syntax und Verwendung |
| | Help-Taste im Hauptfenster | öffnet die Liste mit dem markierten Schlüsselwort und erklärt es. Ist nichts markiert, gilt das Wort am Cursor; ist es kein Schlüsselwort, öffnet sich nur die Liste. „OK“ oder RETURN unter der Erklärung schließt nach der Help-Taste auch die Liste; aus dem Menü geöffnet, oder schon vorher offen, bleibt die Liste stehen (Wünsche von Michael, 2.1.2027) |
| | About MUIBasic5... | Version, Autor, Danksagungen, Lizenz |
| | About MUI... | About-Fenster von MUI |

In der Skizze steht „Save...“ zweimal, in der Beschreibung einmal. Hier einmal übernommen.

## Entschieden am 1.1.2027
- **Kein Ziel AmigaOS 1.3.** Erzeugte Programme laufen ab AmigaOS 2.0. Die Skizze nannte 1.3 oder 3.x; die Auswahl unter „New...“ heißt deshalb „AmigaOS 2.x“ oder „AmigaOS 3.x“. FDConvert unterstützt weiterhin die FD-Dateien von 1.3.
- **Menü „Edit“** und das Häkchen **„FPU verwenden“** ergänzt, beides fehlte in der Skizze. Michael ist einverstanden.

## Neues Programm (Wunsch von Michael, 2.1.2027)
Das Menü „Neu“ und das erste Bild der Toolbar öffnen ein Fenster mit Sprache und System. „Anlegen“ macht daraus einen neuen Text.
- **Sprachen:** AmigaBASIC, MUIBasic5, QuickBASIC, ACE. Die Wahl steht als `REM $DIALECT …` in der ersten Zeile und wird so mit dem Programm gespeichert.
- **QuickBASIC:** Der Text bleibt QuickBASIC. Beim Starten, Kompilieren und im Debugger wandelt `mb5` ihn jedes Mal um; Zeilennummern in Meldungen sind die des Textes. Was auf dem Amiga nicht geht (`DEF SEG`, `PEEK`, `$INCLUDE`), steht nach dem Kompilieren in den Meldungen.
- „QBasic-Programm umwandeln...“ gibt es weiterhin. Es macht aus einem alten Programm dauerhaft eines für MUIBasic5.

## Aussehen nach MUI (Wunsch von Michael, 2.1.2027)
Alles, was MUI einstellen kann, kommt aus den MUI-Einstellungen („MUI Prefs...“). Die Oberfläche legt keine eigenen Farben, Rahmen oder Schriften fest.

| Teil | woher |
|---|---|
| Fenster, Gruppen, Rahmen, Knöpfe, Listen, Register, Eingabefelder, Hilfeblasen, Statusleiste, Debugger | MUI-Einstellungen |
| Editor: Schrift, Hintergrund, Cursor, normale Textfarbe | Seite „TextEditor“ der MUI-Einstellungen |
| Zeilennummern | feste Schrift, Textfarbe und Texthintergrund von MUI, auch Muster und Bilder |
| Toolbar | Rahmen, Hintergrund und Abstände von MUI; die Bilder sind eingebaut und haben eine feste Größe |
| Farben für Schlüsselwörter, Texte, Zahlen, Kommentare | eigene Voreinstellungen, Gruppe „Editor“; „Standardfarben“ stellt unsere wieder ein |
| Haltepunkt und aktuelle Zeile im Debugger | Farbe der Texte und Farbe der Schlüsselwörter |

MUI hat keine Einstellung für Syntaxfarben, darum stehen sie in unseren Voreinstellungen.

## Syntax unter der Maus (Vorschlag von Michael, 2.1.2027)
Steht der Mauszeiger auf einem Schlüsselwort, zeigt die Statusleiste dessen Schreibweisen, sonst wieder ihren alten Text. Die Angaben kommen aus derselben Datei wie „Commands...“. Abschaltbar in den Voreinstellungen, Gruppe „Editor“; ab Werk ist es an. Nur im aktiven Fenster, nicht bei Proportionalschrift. Zu lange Zeilen werden gekürzt, ein breiteres Fenster zeigt mehr.

## Schlüsselwörter in Großbuchstaben (Wunsch von Michael, 2.1.2027)
Häkchen in den Voreinstellungen, Gruppe „Editor“, ab Werk aus. Umgewandelt werden die Schlüsselwörter der Sprache des Programms, beim Laden im ganzen Text und nach der Eingabetaste in der Zeile, die damit zu Ende ist. Texte, Kommentare, `DATA` und eigene Namen bleiben, auch Felder hinter `->`. Ein Name, der wie ein Schlüsselwort heißt (in ACE etwa ein Feld `size`), wird mit umgewandelt; für BASIC ist es derselbe Name. Wurde beim Laden etwas geändert, gilt der Text als geändert. Rückgängig braucht für die Umwandlung einer Zeile zwei Schritte, weil TextEditor.mcc Ersetzen als Löschen und Einfügen speichert.

In den Voreinstellungen wirken die unterstrichenen Buchstaben jetzt auch als Tasten.

„Gehe zu Zeile“ (Amiga+L) zählt die Zeilen des Textes wie die Statusleiste und die Meldungen, nicht die Zeilennummern eines alten Programms. Eine zu große Zahl führt zur letzten Zeile. „Voreinstellungen laden“ liegt dafür auf Amiga+Minus.

## Offen
- Tastenkürzel, Inhalt von Statusleiste und Toolbar: noch festzulegen.
