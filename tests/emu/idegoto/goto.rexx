/* MUIBasic5 - Go to line: the window, by keyboard and by mouse */
options results
address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idegoto/long.bas'
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Wait 2'
address 'MUIBASIC5.1'
'GOTO 1'
'MENU GOTOLINE'
address command 'Wait 1'
call hand 'k1 k5 k10 w10'          /* 150 */
call shot 'goto1'
call hand 'k68 w50'
call tell '150'
call shot 'goto2'
'MENU GOTOLINE'
address command 'Wait 1'
call hand 'k9 k9 k9 w5 a40,-14 l L w50'
call tell 'too far'
'MENU GOTOLINE'
address command 'Wait 1'
call hand 'k7 w5 a-30,-14 l L w50'
call tell 'cancelled'
'MENU GOTOLINE'
address command 'Wait 1'
call hand 'k68 w50'
call tell 'nothing'
'MENU GOTOLINE'
address command 'Wait 1'
call hand 'k3 k69 w50'             /* Esc */
call tell 'escape'
call hand 'k32 w25'                /* goes to the text, in the editor again */
'CHANGED'; say 'typed in the editor:' result
'QUIT FORCE'
exit 0

tell:
    parse arg name
    'CURSOR'
    say name':' result
    return

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg name
    address command 'Execute MB5TEST:shot' name
    return
