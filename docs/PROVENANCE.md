# Herkunft

Jede aus fremden Quellen übernommene Datei wird hier eingetragen.

| Datei | Quelle | Version/Commit | Lizenz | Geändert |
|---|---|---|---|---|
| `core/include/mb5_words.def`, Liste der Schlüsselwörter (bis 1.1.2027 in `mb5_lex.c`) | ACE, `src/ace/c/lexvar.c`, AmigaBASIC- und ACE-Wörter, Copyright (C) 1998 David Benn | Commit 281a136 | Apache 2.0 | 1.1.2027: Liste neu formatiert, Dialekte und eigene Wörter ergänzt |
| `core/src/mb5_check.c`, nur die Namen der GadTools-Tags | ACE, `src/ace/c/gadget.c` (dort aus `libraries/gadtools.h`) | Commit 281a136 | Apache 2.0 | 1.1.2027: nur die Namen übernommen |

`tests/amigabasic/original/`: eigene Testprogramme, vom originalen AmigaBASIC ausgeführt und gespeichert. Enthält keinen Code von AmigaBASIC und keine Programme der Extras-Diskette.

Alles andere im Repo wurde für MUIBasic5 geschrieben.

Beide Listen wurden zuerst aus ACE 3.0.1 gelesen und am 1.1.2027 mit Commit 281a136 verglichen: Wörter und Namen sind gleich.

## Lizenz von ACE (Stand 1.1.2027)
- **Manfred Bergmann** hat Compiler (`src/ace`) und Laufzeit (`src/lib`) mit Erlaubnis von **David Benn** auf Apache 2.0 umgestellt. Beleg: `LICENSE`, `NOTICE` und die Dateiköpfe in https://github.com/mdbergmann/ACEBasic, Commit 281a136. Ein Release mit diesem Stand (3.1.0) ist angekündigt.
- **Weitere Mitwirkende:** Laut Michael (1.1.2027) hat außer David Benn und Manfred Bergmann niemand an der Laufzeit mitgeschrieben.
- **Regel:** ACE-Code nur aus diesem Stand, mit Copyright-Köpfen und Eintrag in `NOTICE`. Nichts aus `utils/ab2ascii-1.3` und `examples/reqed` (GPL) und `ilbm.library` (Freeware). Submodule mit eigener Lizenzdatei einzeln prüfen.

## Nur lokal verwendet (nicht im Repo)
- ACE 3.0.1 (GPL), nur zum Vergleichen: https://github.com/mdbergmann/ACEBasic, Tag 3.0.1. Modullisten und Optionen in `tools/build-ace.sh` folgen den dortigen Makefiles.
- `LICENSE`: unveränderter Text der Apache-Lizenz 2.0.
