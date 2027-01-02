/* MUIBasic5 - a file that is no program has the name of the compiled one */
parse arg ide
if ide = '' then ide = 'MUIBasic5'
options results
address command 'Run >NIL: <NIL: MB5TEST:build/'ide 'MB5TEST:ideinway/demo.bas'
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Wait 2'
address 'MUIBASIC5.1'
'MENU COMPILE'
address command 'Wait 2'
call shot 'inway1'
call hand 'k69 w50'                     /* Esc: nothing happens */
'RESULT'; say 'cancelled:' result exists('MB5TEST:ideinway/demo.exe')
'MENU COMPILE'
address command 'Wait 2'
call hand 'k68 w100'                    /* choose a name */
call shot 'inway2'
call hand 'k68 w50'                     /* the one that is offered */
call ready
say 'compiled:' result exists('MB5TEST:ideinway/demo.exe')
address command 'Delete >NIL: MB5TEST:ideinway/demo.exe'
'MENU COMPILE'                          /* does not ask again */
address command 'Wait 1'
call ready
say 'again:' result exists('MB5TEST:ideinway/demo.exe')
call shot 'inway3'
address command 'MB5TEST:ideinway/demo.exe'
address command 'Type MB5TEST:ideinway/demo'
'QUIT FORCE'
address command 'Wait 2'
say 'port' show('P', 'MUIBASIC5.1')
exit 0

ready:
    do 60
        'BUSY'
        if result = 0 then leave
        address command 'Wait 1'
    end
    'RESULT'
    return result

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg name
    address command 'Execute MB5TEST:shot' name
    return
