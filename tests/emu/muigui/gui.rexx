/* MUIBasic5 - the program of the GUI builder, run and compiled; pictures too */
parse arg name command
address command 'Run >NIL: <NIL:' command '>MB5TEST:muigui/'name'.txt'
address command 'Wait 6'
call shot name'1'
call hand 'a30,42 l L w20'               /* the second name */
call hand 'a90,-44 l L w20 k34 k24 k19 k32 w10 k68 w30'     /* dora, RETURN */
call hand 'm30,4 r w20 m30,17 w20 R w25' /* menu: Loud */
call hand 'a-35,-25 l L w50'             /* Info */
call shot name'2'
call hand 'k51 w50'                      /* C for Close */
call hand 'a8,5 l L w50'
address command 'Wait 2'
address command 'Type MB5TEST:muigui/'name'.txt'
exit 0

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg file
    address command 'Execute MB5TEST:shot' file
    return
