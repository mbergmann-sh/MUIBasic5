/* MUIBasic5 - the Help key in the editor; the pictures have to be looked at */
options results
call case 'marked',   'FIND "PRINT"'     /* a hit is marked */
call case 'start',    'FIND "PRINT *"on"'  /* marked from PRINT on, the cursor is in one */
call case 'partly',   'FIND "LEF"'
call case 'cursor',   'GOTO 2 9'         /* behind LEFT$ */
call case 'nothing',  'GOTO 3 2'         /* zappa: only the list */
exit 0

case:
    parse arg name, command
    address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idehelp/words.bas'
    do 30 while ~show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    address command 'Wait 2'
    address 'MUIBASIC5.1' 'GOTO 1 1'
    address 'MUIBASIC5.1' command
    say name 'rc' rc
    address command 'MB5TEST:build/hand k95 w75'
    address command 'Execute MB5TEST:shot' name
    address 'MUIBASIC5.1' 'QUIT FORCE'
    do 30 while show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    address command 'Wait 1'
    return
