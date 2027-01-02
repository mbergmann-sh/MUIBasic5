/* MUIBasic5 - OK below an explanation; the pictures have to be looked at */
options results
call start
call hand 'k95 w75'                      /* Help: list and text */
call shot 'help1'
call hand 'k68 w50'                      /* RETURN: both go, the editor is active */
call shot 'help2'
call hand 'k95 w75 a-230,-22 l L w50'    /* the same with the mouse */
call shot 'help3'
address 'MUIBASIC5.1' 'MENU COMMANDS'
call hand 'w50 k77 w50'                  /* cursor down: the first entry */
call shot 'menu1'
call hand 'a-230,-22 l L w50'            /* only the text goes */
call shot 'menu2'
address 'MUIBASIC5.1' 'MENU EXPLAIN'     /* the list is open from the menu */
call hand 'w50'
call shot 'both1'
call hand 'k68 w50'                      /* only the text goes */
call shot 'both2'
address 'MUIBASIC5.1' 'QUIT FORCE'
say 'end' rc
exit 0

start:
    address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idehelpok/words.bas'
    do 30 while ~show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    address command 'Wait 2'
    address 'MUIBASIC5.1' 'GOTO 1 1'
    address 'MUIBASIC5.1' 'FIND "PRINT"'
    say 'start' rc
    return

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg file
    address command 'Execute MB5TEST:shot' file
    return
