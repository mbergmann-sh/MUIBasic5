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
| **Project** | New... | Untermenü: Projekt für AmigaOS 2.x oder AmigaOS 3.x |
| | Open... | vorhandenen Quellcode öffnen |
| | Save... | Code im aktiven Editor speichern |
| | Save as... | Code im aktiven Editor unter neuem Namen speichern |
| | Quit | beenden, mit Rückfrage und Hinweis auf ungespeicherte Dateien |
| **Edit** | Undo, Cut, Copy, Paste, Find, Replace | Rückgängig, Ausschneiden, Kopieren, Einfügen, Suchen, Ersetzen |
| **Build** | Run Program | kompilieren und starten |
| | Compile (MC68000), (MC68020), (MC68030), (MC68040), (MC68060) | genau einer ist mit Häkchen gewählt (Mutual Exclude); übersetzt optimiert für diesen Prozessor |
| | Use FPU | Häkchen „FPU verwenden“, unter den Prozessoren |
| | Run in Debugger | im Debugger starten |
| | Breakpoint on/off | Haltepunkt in der Zeile des Cursors; zusätzlich zu Michaels Vorgabe |
| **Tools** | FDConvert | FD-Dateien in `.bmap` umwandeln |
| | Convert QBasic program... | Programm für QBasic wird ein neuer Text, die alte Datei bleibt; Änderungen stehen in den Meldungen |
| | MUI GUI-Builder | |
| | ReAction GUI-Builder | kommt später |
| | GadTools GUI-Builder | kommt später |
| **Prefs** | Preferences | eigenes Fenster: Angaben zum Programmersteller, Standard-Projektpfad, bevorzugte Zielplattform, Optimierung |
| | Save Prefs | Einstellungen global speichern |
| | Save Prefs as... | als `.prefs`-Datei mit eigenem Namen speichern |
| | Load Prefs... | `.prefs`-Datei laden und anwenden |
| | MUI Prefs... | MUI-Einstellungen öffnen |
| **Help** | Manual... („Handbuch“) | an erster Stelle; öffnet das Handbuch als AmigaGuide-Datei, standardmäßig mit MultiView. Das Handbuch selbst entsteht in M9. |
| | Commands... | scrollbare Liste aller Befehle; ein Klick öffnet ein Fenster mit Syntax und Verwendung |
| | About MUIBasic5... | Version, Autor, Danksagungen, Lizenz |
| | About MUI... | About-Fenster von MUI |

In der Skizze steht „Save...“ zweimal, in der Beschreibung einmal. Hier einmal übernommen.

## Entschieden am 1.1.2027
- **Kein Ziel AmigaOS 1.3.** Erzeugte Programme laufen ab AmigaOS 2.0. Die Skizze nannte 1.3 oder 3.x; die Auswahl unter „New...“ heißt deshalb „AmigaOS 2.x“ oder „AmigaOS 3.x“. FDConvert unterstützt weiterhin die FD-Dateien von 1.3.
- **Menü „Edit“** und das Häkchen **„FPU verwenden“** ergänzt, beides fehlte in der Skizze. Michael ist einverstanden.

## Offen
- Tastenkürzel, Inhalt von Statusleiste und Toolbar: noch festzulegen.
