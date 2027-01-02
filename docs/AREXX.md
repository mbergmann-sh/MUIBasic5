# ARexx port of the IDE

The port is called `MUIBASIC5.1`. Commands work on the text of the active tab.
Apart from `MENU` none of them opens a requester. Return code 0 is good, 5 means
"not done", for instance because a file is missing.

| Command | Meaning |
|---|---|
| `OPEN FILE/A` | opens a file, also a tokenised one |
| `NEW SYSTEM/N,DIALECT` | new text; 2 or 3 uses the template for that system; `AMIGABASIC`, `MB5`, `QBASIC` or `ACE` sets the language |
| `SAVE`, `SAVEAS FILE/A` | `SAVE` needs a name and refuses a tokenised original |
| `CLOSE FORCE/S` | closes the tab; a changed text only with `FORCE` |
| `NAME`, `CHANGED`, `LINES`, `CURSOR`, `TEXT`, `STATUS` | ask; the answer is in `RESULT` |
| `HINT` | the syntax the status line shows for the word below the mouse, or nothing |
| `GOTO LINE/A/N,COLUMN/N` | moves the cursor |
| `TYPE TEXT/A,LINE/S` | inserts text at the cursor, with `LINE` also an end of line |
| `EDIT COMMAND/A/F` | a command of TextEditor.mcc, such as `UNDO` or `COPY` |
| `FIND TEXT/A,CASE/S` | finds from the cursor on, then from the top |
| `REPLACE TEXT/A,BY/A,CASE/S` | replaces everywhere; the answer is how often |
| `TARGET CPU/N,FPU/S` | sets the processor, 68000 to 68060; the answer is the target |
| `COMPILE TO` | writes the program beside the text, or to this name |
| `RUN` | compiles to `T:` and starts the program |
| `BUSY`, `RESULT` | 1 while the compiler works; its return code, -1 before |
| `MESSAGES`, `MESSAGE NUMBER/A/N` | number of messages; one as `file\|line:column\|text` |
| `JUMP NUMBER/A/N` | goes to the place of a message and marks the line |
| `BREAK LINE/N` | sets a breakpoint in this line or takes it away; the answer is all lines that have one |
| `DEBUG ACTION/A` | `START`, `GO`, `STEP`, `OVER`, `OUT`, `PAUSE`, `END` |
| `WHERE` | empty: no program; `running`; `end`; or why and where it stands: `breakpoint 12 name`, also `start`, `step`, `pause`, `stop`, `error` |
| `VARIABLE NAME/A` | value of a variable while the program stands still |
| `CALLS` | one line for each call, the last one first: `NAME line file` |
| `CONVERT FILE/A` | makes a `.bmap` from an FD file |
| `QBASIC FILE/A` | makes a new text from a program for QBasic; the changes are in the messages |
| `MENU ITEM/A` | `MANUAL`, `NEW`, `FIND`, `GOTOLINE`, `PREFERENCES`, `COMMANDS`, `SHOWCOMMAND`, `EXPLAIN` (the Help key), `EXPLAINED` (OK in its window), `DIRECT`, `ABOUT`, `OPEN`, `SAVEAS`, `FDCONVERT`, `QBASIC`, `MUIGUI`, `COMPILE`, `DEBUG`, `SAVEPREFS`, `MUIPREFS`, `ABOUTMUI`: as if chosen from the menu |
| `BUILDER ACTION/A,VALUE/F` | the GUI builder: `OPEN` (a file or only the window), then `NEW`, `SAVE` (a file or the same), `ADD` a kind as in the file, `CHOOSE` a name or the line in the tree, `SET` a property and its value, `UP`, `DOWN`, `DROP` below a line of the tree, `WRAP` in a new group, `UNWRAP` a group, `DOUBLE`, `DELETE`, `UNDO`, `PREVIEW` (on and off), `PROGRAM`, `TREE` (the answer is all objects, `>` is the chosen one) |
| `QUIT FORCE/S` | ends the IDE; without `FORCE` it asks |

`COMPILE` and `RUN` come back at once. Wait until `BUSY` answers 0, then ask for
`RESULT` and `MESSAGES`. See `tests/emu/ide/ide.rexx`.
`DEBUG` comes back at once, too: ask `WHERE` until it is not `running`. See
`tests/emu/idedebug/debug.rexx`.
