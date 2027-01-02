/* MUIBasic5 - Convert QBasic program: by name, with the requester, and run it */
options results
address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5'
call there
address 'MUIBASIC5.1'
'QBASIC MB5TEST:qbasic/wave.bas'
say 'rc' rc
'NAME'; say 'name' result
'MESSAGES'; n = result
say 'messages' n
do i = 0 to n - 1
    'MESSAGE' i; say result
end
call shot 'qb_text'
'SAVEAS MB5TEST:qbasic/wave.out'
'QBASIC MB5TEST:build/mb5'
say 'no program: rc' rc
'CLOSE FORCE'
'QBASIC MB5TEST:qbasic/wave.bas'

/* the menu, and the requester, which starts where the first text came from */
call hand 'm300,300 r m207,5 w25'
call shot 'qb_menu'
call hand 'm900,700 w5 R w10'
'MENU QBASIC'
address command 'Wait 2'
call shot 'qb_requester'
call hand 'k69 w50'

/* the new text runs without being saved */
'RUN'
do 60
    'BUSY'
    if result = 0 then leave
    address command 'Wait 1'
end
'RESULT'; say 'compiled' result
address command 'Wait 6'
call shot 'qb_run'
call hand 'k64 w100 k64 w100'
'QUIT FORCE'
exit 0

there:
    do 30 while ~show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    return

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg name
    address command 'Execute MB5TEST:shot' name
    return
