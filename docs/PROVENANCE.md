# Herkunft

Jede aus fremden Quellen übernommene Datei wird hier eingetragen.

| Datei | Quelle | Version/Commit | Lizenz | Geändert |
|---|---|---|---|---|
| `core/include/mb5_words.def`, Liste der Schlüsselwörter (bis 1.1.2027 in `mb5_lex.c`) | ACE, `src/ace/c/lexvar.c`, AmigaBASIC- und ACE-Wörter, Copyright (C) 1998 David Benn | 3.0.1 | GPL v2 oder später | 1.1.2027: Liste neu formatiert, Dialekte und eigene Wörter ergänzt |
| `core/src/mb5_check.c`, nur die Namen der GadTools-Tags | ACE, `src/ace/c/gadget.c` (dort aus `libraries/gadtools.h`) | 3.0.1 | GPL v2 oder später | 1.1.2027: nur die Namen übernommen |

`tests/amigabasic/original/`: eigene Testprogramme, vom originalen AmigaBASIC ausgeführt und gespeichert. Enthält keinen Code von AmigaBASIC und keine Programme der Extras-Diskette.

Alles andere im Repo wurde für MUIBasic5 geschrieben.

## Erlaubnis der ACE-Autoren (Stand 1.1.2027)
- **Manfred Bergmann** hat per Mail geantwortet (liegt bei Michael, nicht im Repo). Er begrüßt das Projekt und will seinen ACE-Fork, Compiler und Laufzeit, auf Apache-2 oder MIT umstellen. MUIBasic5 könne die GPL wählen.
- Er zitiert eine Mail von **David Benn**, nach der dieser ihm für den Fork jede Lizenz freistellt und einen Hinweis auf das ursprüngliche ACE und dessen Lizenz für angemessen hält. Davids direkte Antwort an Michael steht aus.
- **Weitere Mitwirkende:** Laut Michael (1.1.2027) hat außer David Benn und Manfred Bergmann niemand an der Laufzeit mitgeschrieben.
- **Noch nicht beantwortet:** die Laufzeit-Ausnahme für kompilierte Programme ausdrücklich, GPL v2 oder v3. Michael fragt Manfred, wann die Lizenz umgestellt wird.
- **Folge:** Sobald der Fork mit der neuen Lizenz veröffentlicht ist, braucht die Laufzeit voraussichtlich keine Ausnahme mehr. Bis dahin gilt für alle ACE-Teile weiter die GPL. Apache-2 passt zu GPL v3, nicht zu reiner v2; „v2 oder später“ erlaubt v3.

## Nur lokal verwendet (nicht im Repo)
- ACE 3.0.1 (GPL): https://github.com/mdbergmann/ACEBasic, Tag 3.0.1. Modullisten und Optionen in `tools/build-ace.sh` folgen den dortigen Makefiles.
