/* MUIBasic5 - what the other tests of the IDE leave out */
options results
address workbench
'WINDOW MB5TEST:bench OPEN ACTIVATE'
address command 'Wait 2'
'ICON WINDOW MB5TEST:bench NAMES MUIBasic5 SELECT'
'MENU WINDOW MB5TEST:bench INVOKE ICONS.OPEN'
call there
say 'from the Workbench' show('P', 'MUIBASIC5.1')
if ~show('P', 'MUIBASIC5.1') then do
    address command 'Execute MB5TEST:shot workbench'
    address command 'Run >NIL: <NIL: MB5TEST:bench/MUIBasic5'
    call there
end
address 'MUIBASIC5.1'

/* preferences: first field is the name of the author */
'MENU PREFERENCES'
address command 'Wait 1'
call hand 'k66 w10 k33 k18 w10'
call shot 'prefs'
'MENU SAVEPREFS'
address command 'Wait 1'
'QUIT FORCE'
do 20 while show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Run >NIL: <NIL: MB5TEST:bench/MUIBasic5'
call there
'NEW 3'
'TEXT'; say left(result, pos('0a'x, result) - 1)

/* an FD file */
'SAVEAS T:iderest.bas'
'CONVERT MB5TEST:iderest/testlib_lib.fd'
call ready
'RESULT'; say 'convert' result exists('T:testlib.bmap')
'STATUS'; say result
'MESSAGES'; say 'messages' result

/* file requesters */
address command 'Copy T:iderest.bas T:s'
'MENU OPEN'
address command 'Wait 2'
call shot 'open'
call hand 'k33 w5 k68 w100'        /* s: the requester starts where the text is */
'NAME'; say 'opened' result
'MENU FDCONVERT'
address command 'Wait 2'
call shot 'fd'
call hand 'k69 w50'

/* direct mode */
'MENU DIRECT'
address command 'Wait 3'
call hand 'k54 w5 k68 w25'
call shot 'direct'
'MENU ABOUTMUI'
address command 'Wait 2'
call shot 'mui'
'STATUS'; say result
'QUIT FORCE'
exit 0

there:
    do 20 while ~show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    return

ready:
    do 60
        'BUSY'
        if result = 0 then return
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
