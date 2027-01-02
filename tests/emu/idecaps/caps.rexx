/* MUIBasic5 - keywords in capitals: when a program is loaded and after RETURN */
options results
address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idecaps/caps.bas'
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Wait 2'
address 'MUIBASIC5.1'
call tell 'switched off'
'CLOSE FORCE'
'MENU PREFERENCES'
address command 'Wait 2'
call hand 'k36 w25'                /* German: _gross */
call shot 'prefs'
call hand 'k53 w50'                /* _Benutzen */
'OPEN MB5TEST:idecaps/caps.bas'
call tell 'loaded'
'OPEN MB5TEST:idecaps/caps.b'
call tell 'ACE'
'NEW 3 AMIGABASIC'
'GOTO 99'
/* print a, goto b, rem for, print c without RETURN */
call hand 'k25 k19 k23 k54 k20 k64 k32 k68 k36 k24 k20 k24 k64 k53 k68'
call hand 'k19 k18 k55 k64 k35 k24 k19 k68 k25 k19 k23 k54 k20 k64 k51 w50'
call tell 'typed'
call shot 'typed'
'NEW 3 AMIGABASIC'
'GOTO 99'
call hand 'k25 k19 k23 k54 k20 k64 k32 k68 w50'
'EDIT UNDO'; call tell 'undo'
'EDIT UNDO'; call tell 'undo'
'EDIT REDO'; 'EDIT REDO'; address command 'Wait 1'; call tell 'redo'
call shot 'redo'
'QUIT FORCE'
exit 0

tell:
    parse arg name
    'CHANGED'; changed = result
    'CURSOR'; at = result
    'TEXT'
    say '---' name 'changed' changed 'cursor' at
    text = result
    do while text ~= ''
        parse var text line '0a'x text
        if left(line, 1) ~= "'" & line ~= '' then say line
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
