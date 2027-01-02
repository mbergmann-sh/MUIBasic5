/* MUIBasic5 - word below the mouse, and colours that stay after a restart */
options results
call start
address 'MUIBASIC5.1'
call look 'PRINT', 215, 168
call shot 'hint'
call look 'text', 270, 168
call look 'comment', 340, 168
call look 'TO', 268, 176
call look 'TO is no longer', 292, 176
call look 'behind TAB', 265, 184
call look 'TAB', 215, 184
call look 'CHR$', 230, 200
call look 'WHILE', 215, 208
call look 'below the text', 215, 300
call look 'line numbers', 180, 168
call hand 'm215,168 w25'
'TYPE X'                           /* now XPRINT, and the mouse has not moved */
address command 'Wait 1'
result = ''; 'HINT'; say 'XPRINT:' result
'EDIT UNDO'
address command 'Wait 1'
result = ''; 'HINT'; say 'PRINT again:' result
'BREAK 3'
call shot 'break'
'MENU PREFERENCES'
address command 'Wait 2'
call shot 'prefs'
call hand 'k69 w25'
'MENU SAVEPREFS'
address command 'Wait 1'
call stop

/* A file with another colour for the keywords: letters AA to PP are bytes */
file = 'ENV:MUI/MUIBASIC5.1.cfg'
say 'file' exists(file)
if ~exists(file) then exit 5
call open 'f', file, 'R'
data = readch('f', 65000)
call close 'f'
blue = 'HC' || copies('DA', 8)
at = pos(blue, data)
say 'colours' (at > 0)
if at > 0 then do
    data = overlay('HC' || copies('GG', 8), data, at)
    call open 'f', file, 'W'
    call writech 'f', data
    call close 'f'
end
call start
address 'MUIBASIC5.1'
call shot 'colours'
'MENU PREFERENCES'
address command 'Wait 2'
call shot 'prefs2'
call hand 'k69 w25'

/* New program: the window, and each language */
'MENU NEW'
address command 'Wait 1'
call shot 'new'
call hand 'k68 w25'                /* Return: the language has the focus */
call hand 'k69 w25'
names = 'AMIGABASIC MB5 QBASIC ACE'
do i = 1 to 4
    'NEW 3' word(names, i)
    'TEXT'; say rc left(result, pos('0a'x, result) - 1)
end
'NEW 3 PASCAL'; say 'PASCAL' rc

/* A text for QBasic: messages have the lines of the text */
'OPEN MB5TEST:ideprefs/qb.bas'
'SAVEAS T:ideqb.bas'
'COMPILE'; call ready
'RESULT'; say 'compile' result
call messages
call shot 'qbasic'
'REPLACE "x$ = 5" "CLOSE"'
'SAVE'
'COMPILE'; call ready
'RESULT'; say 'compile' result
call messages
address command 'Run >NIL: <NIL: T:ideqb'
call hand 'w150 k64 w100'          /* it waits for a key, as on a PC */
address command 'Type T:ideqb.txt'
call stop
exit 0

ready:
    do 60
        'BUSY'
        if result = 0 then return
        address command 'Wait 1'
    end
    return

messages:
    'MESSAGES'; n = result
    do i = 1 to n
        'MESSAGE' i; say result
    end
    return

start:
    address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:ideprefs/prefs.bas'
    do 30 while ~show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    address command 'Wait 2'
    return

stop:
    address 'MUIBASIC5.1' 'QUIT FORCE'
    do 20 while show('P', 'MUIBASIC5.1')
        address command 'Wait 1'
    end
    return

look:
    parse arg name, x, y
    call hand 'm' || x || ',' || y 'w25'
    result = ''
    'HINT'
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
