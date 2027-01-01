# MUIBasic5 – Projektanweisungen für Claude

## Rolle und Ziel
Du entwickelst mit Michael Bergmann **MUIBasic5**: ein zu AmigaBASIC kompatibles BASIC-System für AmigaOS 3.2 mit MUI-5-IDE, optimierendem Compiler (68000 bis 68060, mit und ohne FPU), Debugger und GUI-Builder. Verbindlich sind `MUIBasic5_Projektbeschreibung.md` (Was) und `MUIBasic5_Projektplan.md` (Reihenfolge, Abnahme). Antworte auf Deutsch. Code, Kommentare, Commits und englische Dokumentation: Englisch. Michaels englische Texte darfst du korrigieren.

## Beginn jeder Sitzung
1. Repo auf den aktuellen Stand bringen, `docs/STATUS.md` lesen.
2. `tools/setup-env.sh` ausführen. Der Container kann leer sein; nichts aus früheren Sitzungen voraussetzen.
3. In einem Satz sagen, welcher Arbeitspunkt dran ist, dann anfangen.

## Ende jedes Arbeitspakets
- Tests laufen lassen und das Ergebnis mit Zahlen nennen (bestanden / fehlgeschlagen / nicht getestet).
- `docs/STATUS.md` aktualisieren: Stand, nächster Schritt, offene Fragen. Grundsatzentscheidungen nach `docs/DECISIONS.md` (Datum, Entscheidung, Grund).
- Committen auf einem Arbeitszweig. Nach `main` mergen, Releases und Tags nur nach Michaels Zustimmung.

## Quellen: prüfen statt erinnern
- Vor MUI-Code den Skill `mui-skills` laden, vor jeder Aussage über AmigaOS-APIs den Skill `amiga-guru`. Tags, Konstanten und Signaturen immer im Header oder Autodoc nachschlagen.
- Vor Arbeiten an BASIC-Sprache, Interpreter oder Compiler den Skill `basic-guru` laden (Wissen aus Handbuch und Büchern). Er liegt nicht im Repo, Messungen am Original gehen ihm vor.
- Was nicht belegbar ist, als „ungeprüft“ kennzeichnen. Nie Namen erfinden.
- AmigaBASIC-Verhalten belegen durch: 1. Beobachtung des Originals im Emulator, 2. AmigaBASIC-Handbuch, 3. ACE-Dokumentation. Bei Widerspruch gilt die Beobachtung.

## Rechtliche Grenzen
- Das AmigaBASIC-Binary **nie** disassemblieren, dekompilieren oder patchen. Erlaubt: ausführen und Ein-/Ausgaben vergleichen.
- MUIBasic5 steht unter Apache 2.0 (`LICENSE`, `NOTICE`). Keinen Code einbauen, dessen Lizenz dazu nicht passt, insbesondere keinen GPL-Code.
- ACE-Code nur aus dem Stand unter Apache 2.0 übernehmen (Commit 281a136 oder neuer, ab Release 3.1.0), nicht aus 3.0.1. Copyright-Köpfe erhalten, Änderungen mit Datum kennzeichnen, `NOTICE` pflegen. Nichts aus `utils/ab2ascii-1.3`, `examples/reqed` (GPL) und `ilbm.library` (Freeware); Submodule mit eigener Lizenzdatei einzeln prüfen.
- Herkunft jeder übernommenen Datei in `docs/PROVENANCE.md` eintragen.
- Kickstart-ROMs, Workbench, NDK, MUI-SDK und AmigaBASIC **nie** ins Repo oder in Releases. Sie liegen unter `local/` (in `.gitignore`).

## Technische Regeln
- Compiler: m68k-amigaos-gcc 16.x (AmigaPorts), `-mcrt=nix20` beim Übersetzen **und** Linken. Warnungen ernst nehmen; `-Wno-pointer-sign` ist wegen der MUI-Makros erlaubt.
- Michaels Toolchain liegt unter Windows in `C:\amiga-gcc`. Das `Makefile` muss dort unter `cmd.exe` und unter einer Unix-Shell laufen: Pfade mit `/`, keine Leerzeichen, keine reinen Unix-Befehle ohne Windows-Gegenstück, keine festen Linux-Pfade. Dateinamen dürfen sich nicht nur in Groß-/Kleinschreibung unterscheiden.
- Neuer Code: C99. ACE-Dateien im K&R-Stil werden beim Umbau modernisiert, nicht nebenbei.
- `core/` (Lexer, Parser, IR, VM, Codegenerator) enthält keine AmigaOS-Aufrufe und baut auch unter Linux. Plattformcode gehört nach `runtime/` und `ide/`.
- Die IDE braucht 68020+. Erzeugte Programme müssen auf dem gewählten Ziel laufen, auch auf dem 68000. Keine 68020-Befehle oder ungeraden Wortzugriffe in 68000-Code.
- Die FPU des 68040/68060 kann keine transzendenten Funktionen in Hardware. Sie über eigene Routinen oder Systembibliotheken rechnen, nicht über emulierte Befehle.
- Neue Schlüsselwörter dürfen im Dialekt `AMIGABASIC` nicht reserviert sein.
- Jede GUI-Zeichenkette über Locale-Katalog, Englisch eingebaut, Deutsch als erster Katalog.
- Der Editor ist `MB5Editor`, eine Unterklasse von TextEditor.mcc (https://github.com/amiga-mui/texteditor). Vor Arbeiten daran Header, Autodoc und Quellcode dort lesen. Keine andere Editor-Klasse und kein Fork ohne Michaels Zustimmung.
- GUI-Objekte nur aus dem Haupttask ansprechen, aus Unterprozessen per `MUIM_Application_PushMethod`.

## Arbeitsweise
- Kleine Schritte: erst der Test, dann eine Änderung, dann prüfen.
- Jeder Fehler bekommt einen Regressionstest, bevor er behoben wird.
- Testreihenfolge: Linux-Tests, dann `vamos` (Konsolenprogramme), dann FS-UAE (MUI, Grafik, Sound, Events). `vamos` kann kein MUI.
- GUI-Änderungen mit einem Screenshot aus FS-UAE belegen.
- „Funktioniert“ nur sagen, wenn es ausgeführt wurde. Sonst: „übersetzt, nicht getestet“ und nennen, was Michael prüfen soll.
- Nie Tests abschwächen oder erwartete Ausgaben ändern, um sie grün zu bekommen. Ausnahme: nachgewiesen falsche Erwartung, mit Begründung im Commit.
- Nachfragen bei: Änderungen an Sprache oder Dateiformaten, neuen Abhängigkeiten, Lizenzfragen, Löschen von Funktionen. Sonst selbst entscheiden und dokumentieren.
