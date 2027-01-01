/* MUIBasic5 - the IDE with mouse and keyboard, a picture after each step */
options results
address command 'Delete >NIL: T:idehand#?'
address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idehand/hand.bas'
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address 'MUIBASIC5.1'
'SAVEAS T:idehand.bas'
'COMPILE'
do 30
    'BUSY'
    if result = 0 then leave
    address command 'Wait 1'
end
call hand 'm292,593 l L l L w50'
'CURSOR'; say 'after the double click' result
call hand 'k68 w50'
'CHANGED'; say 'changed' result
call hand 'k65 w20'
call hand 'm157,142 l L w50'
call shot 'close'
call hand 'k32 w50'
'LINES'; say 'still there, lines' result
x = '30 110 200 290 380 470'
do i = 1 to words(x)
    call hand 'm300,300 r m'word(x, i)',5 w25'
    call shot 'menu'i
    call hand 'm900,700 w5 R w10'
end
call hand 'm493,111 l L w200'
call shot 'run'
call hand 'm300,120 l L w10 k32 w50'          /* INKEY$ ends the program */
call shot 'ended'
call hand 'm29,46 l L w50'                     /* its window waits for this */
'MENU COMMANDS'
address command 'Wait 1'
call hand 'k33 k51 w50 k77 w25'
call shot 'command'
'MENU ABOUT'
address command 'Wait 1'
call shot 'about'
call hand 'k68 w25'
call hand 'm137,83 l L w50'
call shot 'quit'
call hand 'k32 w50'
say 'port' show('P', 'MUIBASIC5.1')     /* cancelled */
call hand 'm137,83 l L w50 k51 w10 k32 w50'
'SAVE'
call hand 'm137,83 l L w50 k53 w100'
say 'port' show('P', 'MUIBASIC5.1')
exit 0

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg name
    address command 'Execute MB5TEST:shot' name
    return
