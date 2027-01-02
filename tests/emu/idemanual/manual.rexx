/* MUIBasic5 - the menu opens the manual; then the waiting loop of the page about ARexx */
options results
address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5 MB5TEST:idemanual/hello.bas'
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Wait 2'
address 'MUIBASIC5.1'
'RUN'
n = 0
DO UNTIL RESULT = 0
    ADDRESS COMMAND 'Wait 1'
    n = n + 1
    if n > 30 then do; say 'FAIL: the loop does not end'; leave; end
    'BUSY'
END
'RESULT'
say 'compiled' result
'MENU MANUAL'
say 'manual rc' rc
address command 'Wait 4'
address command 'Execute MB5TEST:shot manual'
'QUIT FORCE'
exit 0
