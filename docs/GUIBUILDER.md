# MUI-GUI-Builder

Tools, „MUI GUI-Builder“ (Amiga+J). Auch eine `.mbgui`-Datei, die mit „Öffnen“ oder als Argument kommt, öffnet ihn.

## Fenster
- Links stehen die 18 Arten von Objekten. Ein Klick fügt eins in das gewählte Objekt ein oder dahinter, wenn es dort nicht hineinpasst. Der erste Menüpunkt legt Menüleiste und Menü mit an.
- In der Mitte steht der Baum: Art, Name, Text. Darunter: Hoch, Runter (auch in Gruppen hinein und heraus), Verdoppeln, Löschen, „In Gruppe setzen“ (eine neue Gruppe um das gewählte Objekt), „Gruppe auflösen“ (der Inhalt bleibt). Zeilen lassen sich mit der Maus ziehen: Unter der Zeile einer Gruppe kommt das Objekt in die Gruppe, sonst hinter das Objekt darüber.
- Rechts stehen die Eigenschaften des gewählten Objekts. Änderungen gelten sofort.
- „Vorschau“ zeigt das Fenster des gewählten Objekts mit echten MUI-Objekten; noch ein Klick schließt sie. Nach Texteingaben erneuert sie sich mit RETURN.
- „Rückgängig“ nimmt die letzten 30 Schritte zurück. Tippen in einem Feld ist ein Schritt.
- „Programm“ speichert die `.mbgui` und legt das Programm gleichen Namens mit `.bas` in einem Register an oder erneuert es dort. Gespeichert wird das Programm erst mit „Speichern“.

## Ereignisse
Ein Ereignis nennt eine SUB. Fehlt sie im Programm, wird sie leer angelegt. Ohne SUB gehen `*QUIT` (Programm beenden), `*CLOSE` (dieses Fenster schließen) und `*OPEN name` (Fenster öffnen).

## Datei `.mbgui`
Text, eine Zeile je Eigenschaft; gespeichert wird nur, was vom Vorgabewert abweicht:

```
MBGUI 1
APPLICATION
  WINDOW main
    Title = "Names"
    OnClose = "*QUIT"
    LIST names
      Entries = "Anna|Bert|Carla"
      OnDoubleClick = ShowInfo
    END
  END
END
```

## Erzeugtes Programm
- Erneuert wird nur der Teil zwischen `REM ==== GUI begin` und `REM ==== GUI end`. Alles davor und dahinter bleibt Zeichen für Zeichen; neue SUBs kommen vor diesen Teil. Gelöschte Ereignisse lassen ihre SUB stehen.
- Jedes Objekt mit Namen ist eine globale Variable, zum Beispiel `MUIListInsert names, "Doris"`.
- `GuiCreate` baut die Fenster, `GuiRun` wartet auf Ereignisse, `GuiQuit` beendet das Warten, `GuiDispose` räumt auf. `GuiApp` ist 0, wenn MUI die Fenster nicht anlegen kann.
- Die Hilfsroutinen für MUI (`ide/modules/mui.bas`) stehen im Programm, es braucht keine weiteren Dateien und keine `.bmap`.
- Ohne Angabe ist der Titel der Anwendung der Name der Datei.

In der Shell: `mb5 --gui datei.mbgui programm.bas`. ARexx: `BUILDER` in `AREXX.md`.
