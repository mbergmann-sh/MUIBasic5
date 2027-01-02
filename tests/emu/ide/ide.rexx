/* MUIBasic5 - test of the IDE through its ARexx port */
options results
parse arg tool                                   /* cpu040.script gives another one */
if tool = '' then tool = 'MB5TEST:build/MUIBasic5'
address command 'Delete >NIL: T:idetest#?'
address command 'Run >NIL: <NIL:' tool
if ~there() then do
    say 'FAIL: the port MUIBASIC5.1 does not come'
    exit 20
end
address 'MUIBASIC5.1'

/* a new program with a loop that does not end */
'NEW'
call type 'OPEN "T:idetest.txt" FOR OUTPUT AS 1'
call type 'i=1'
call type 'WHILE i<4'
call type '  PRINT #1,i*i'
call type '  i=i+1'
call type 'CLOSE 1'
'LINES';          say 'lines' result
'CHANGED';        say 'changed' result
'CLOSE';          say 'close without FORCE' rc
'COMPILE';        say 'compile without a name' rc
'SAVEAS T:idetest.bas'; say 'save' rc
'CHANGED';        say 'changed' result
'NAME';           say 'name' right(result, 11)
call compile
'MESSAGES';       say 'messages' result
'MESSAGE 1';      say rc result
'JUMP 1'
'CURSOR';         say 'cursor' result
address command 'Execute MB5TEST:shot ide-error'

/* corrected: WEND before CLOSE */
'GOTO 6 1'
'TYPE WEND LINE'
'CURSOR';         say 'cursor' result
'SAVE';           say 'save' rc
call compile
'MESSAGES';       say 'messages' result
say 'program' exists('T:idetest')
'RUN'
call ready
do 20 while ~exists('T:idetest.txt')
    call wait
end
call wait
call wait
address command 'Type T:idetest.txt'

/* find, replace, undo */
'FIND "PRINT"';   say 'find' rc
'CURSOR';         say 'cursor' result
'FIND "nowhere"'; say 'find' rc
'REPLACE "i" "iii" CASE'; say 'replaced' result
'TEXT';           say result
'EDIT UNDO';      say 'undo' rc

/* a tokenised file becomes plain text and is not overwritten */
'OPEN MB5TEST:ide/old.bas'; say 'open' rc
'TEXT';           say result
'SAVE';           say 'save' rc
'SAVEAS T:idetest2.bas'; say 'save' rc
address command 'Type T:idetest2.bas'
'OPEN T:nothing.bas'; say 'open' rc

/* the target */
'TARGET 68040 FPU'; say 'target' result
'TARGET 68000 FPU'; say 'target' rc
call compile
'MESSAGES';       say 'messages' result
'NEW 2'
'TARGET';         say 'target' result
'NEW 3'
address command 'Execute MB5TEST:shot ide-tabs'
'MENU FIND'; call wait
address command 'Execute MB5TEST:shot ide-find'
'MENU PREFERENCES'; call wait
address command 'Execute MB5TEST:shot ide-prefs'
'MENU COMMANDS'; call wait
address command 'Execute MB5TEST:shot ide-commands'
'CLOSE FORCE';    say 'close' rc
'CLOSE FORCE';    say 'close' rc
'NAME';           say 'name' right(result, 12)
'CLOSE FORCE';    say 'close' rc
'CLOSE FORCE';    say 'close' rc
'CLOSE FORCE';    say 'close' rc
'LINES';          say 'lines' result
'QUIT FORCE'
address command
do 20 while show('P', 'MUIBASIC5.1')
    call wait
end
say 'port' show('P', 'MUIBASIC5.1')
call wait
'List >T:idetest.list T: PAT MUIBasic5-#? LFORMAT %N'
say 'left in T:' lines('T:idetest.list')
exit 0

type: procedure
    parse arg line
    address 'MUIBASIC5.1' 'TYPE "'escape(line)'" LINE'
    return

/* quotes and stars for a template */
escape: procedure
    parse arg s
    t = ''
    do i = 1 to length(s)
        c = substr(s, i, 1)
        if c = '"' | c = '*' then t = t || '*'
        t = t || c
    end
    return t

compile:
    'COMPILE'
    if rc ~= 0 then say 'compile' rc
    call ready
    'RESULT';     say 'result' result
    return

ready:
    do 120
        'BUSY'
        if result = 0 then return
        call wait
    end
    say 'FAIL: the compiler does not end'
    return

wait:
    address command 'Wait 1'
    return

there: procedure
    do 30
        if show('P', 'MUIBASIC5.1') then return 1
        address command 'Wait 1'
    end
    return 0

lines: procedure
    parse arg file
    n = 0
    if open(f, file, 'R') then do
        do while ~eof(f)
            if readln(f) ~= '' then n = n + 1
        end
        call close f
    end
    return n
