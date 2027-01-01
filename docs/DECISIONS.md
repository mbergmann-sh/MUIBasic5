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
