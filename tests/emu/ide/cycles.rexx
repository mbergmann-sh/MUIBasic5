/* MUIBasic5 - starts and ends the IDE again and again; memory must not go away.
 *
 * MUI 5 itself loses some with every window and every picture, and no program
 * can prevent it (tests/ide/leak.c). So a program with the same parts, but
 * without anything of ours, is measured too, and the IDE may not lose more. */
parse arg times
if times = '' then times = 50
plain = measure(10, 'MB5TEST:build/leak 21 1 ONCE')
ide = measure(times, '')
say 'bytes lost each time: MUI alone' plain', the IDE' ide
if ide > plain + 500 then say 'FAIL: the IDE loses memory'
exit 0

measure: procedure
    parse arg times, command
    call cycle 3, command
    first = memory()
    call cycle times, command
    return (first - memory()) % times

cycle: procedure
    parse arg n, command
    do n
        if command ~= '' then do
            address command 'Run >NIL: <NIL:' command
            address command 'Wait 2'
            iterate
        end
        address command 'Run >NIL: <NIL: MB5TEST:build/MUIBasic5'
        do 30 while ~show('P', 'MUIBASIC5.1')
            address command 'Wait 1'
        end
        if ~show('P', 'MUIBASIC5.1') then do
            say 'FAIL: no start'
            exit 20
        end
        address 'MUIBASIC5.1' 'QUIT FORCE'
        do 30 while show('P', 'MUIBASIC5.1')
            address command 'Wait 1'
        end
    end
    return

memory: procedure
    address command 'Wait 2'
    address command 'Avail >NIL: FLUSH'
    address command 'Avail >T:avail FLUSH TOTAL'
    call open f, 'T:avail', 'R'
    free = readln(f)
    call close f
    return word(free, 1)
