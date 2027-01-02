/* MUIBasic5 - the debugger of the IDE */
options results
address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idedebug/sum.bas'
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address 'MUIBASIC5.1'
'SAVEAS T:idedebug.bas'

/* find the mistake: stop in the SUB and look at the variables */
'BREAK 12';                say 'breakpoints' result
'MENU DEBUG'
call stands;               say place
'VARIABLE SUM';            say 'SUM' result
'VARIABLE AMOUNT';         say 'AMOUNT' result
'VARIABLE AMUONT';         say 'AMUONT' result
'CALLS';                   say 'calls' result
address command 'Execute MB5TEST:shot breakpoint'
'DEBUG STEP'; call stands; say place
'DEBUG OUT';  call stands; say place
'VARIABLE TOTAL';          say 'TOTAL' result
'DEBUG GO';   call stands; say place
'VARIABLE N';              say 'N' result
'DEBUG STEP'; call stands
'DEBUG STEP'; call stands
'DEBUG STEP'; call stands
'DEBUG OVER'; call stands; say place
'BREAK 12';                say 'breakpoints' result
'DEBUG GO';   call gone;   say 'where' place
say 'sum before' sum()

/* correct it; the breakpoint moves with its line */
'REPLACE amuont amount';   say 'replaced' result
'BREAK 9'
'GOTO 1 1'
'TYPE "'' corrected" LINE'
'BREAK';                   say 'breakpoints' result
'DEBUG START'; call stands; say place
'DEBUG GO';   call gone
say 'sum after' sum()
'SAVE'

/* the IDE goes on working while a program runs; pause, follow, new breakpoint */
'OPEN MB5TEST:idedebug/loop.bas'
'DEBUG START'; call stands; say place
'DEBUG GO'
'WHERE';                   say result
'NEW'
'TYPE "PRINT 1"'
'COMPILE T:idedebug2'
do 30
    'BUSY'
    if result = 0 then leave
    address command 'Wait 1'
end
'RESULT';                  say 'compiled meanwhile' result
'CLOSE FORCE'
'WHERE';                   say result
'DEBUG PAUSE'; call stands; say word(place, 1) word(place, 3)
'DEBUG GO'
'BREAK 4';    call stands; say place
'BREAK 4'
'DEBUG GO'
address command 'Wait 1'
'WHERE';                   say result
'DEBUG END';  call gone;   say 'ended' place

/* an error, and breakpoints with the mouse */
'NEW'
'TYPE "a=5" LINE'
'TYPE "b=0" LINE'
'TYPE "PRINT a\b" LINE'
address command 'MB5TEST:build/hand m187,178 l L w25'
'BREAK';                   say 'mouse' result
address command 'Execute MB5TEST:shot mouse'
'DEBUG START'; call stands; say subword(place, 1, 2)
'DEBUG GO';   call stands; say subword(place, 1, 2)
'STATUS';                  say subword(result, 1, 4)
address command 'Execute MB5TEST:shot error'
'DEBUG STEP';              say 'step after an error' rc
'DEBUG END';  call gone
'MESSAGES';                say 'messages' result
'MESSAGE 1';               say substr(result, pos('|', result))

/* a program says itself that it is for MUIBasic5 */
'NEW'
'TYPE "REM $DIALECT MB5" LINE'
'TYPE "DO: n = n + 1: LOOP UNTIL n = 3" LINE'
'DEBUG START'; call stands; say word(place, 1)
'DEBUG GO';   call gone
'COMPILE T:idedebug3'
do 30
    'BUSY'
    if result = 0 then leave
    address command 'Wait 1'
end
'RESULT';                  say 'dialect' result
address command 'Execute MB5TEST:shot dialect'
'CLOSE FORCE'

/* quit while a program runs */
'CLOSE FORCE'
'DEBUG START'; call stands
'DEBUG GO'
'QUIT FORCE'
do 20 while show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Wait 2'
say 'port' show('P', 'MUIBASIC5.1')
exit 0

stands:                     /* until the program stands still or has ended */
    do 30
        call where
        if place ~= '' & place ~= 'running' then return
        address command 'Wait 1'
    end
    return

gone:                       /* until its process has ended */
    do 30
        call where
        if place = '' then return
        address command 'Wait 1'
    end
    return

where:
    result = ''
    'WHERE'
    place = result
    return

sum:
    if ~open(f, 'T:idedebug.txt', 'R') then return 'no file'
    line = readln(f)
    call close f
    return strip(line)
