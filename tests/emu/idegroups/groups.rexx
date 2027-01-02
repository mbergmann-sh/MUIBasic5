/* MUIBasic5 - M8: groups around objects that are there already, and lines of the tree
   dragged with the mouse */
parse arg ide
if ide = '' then ide = 'MUIBasic5'
options results
signal on syntax
address command 'Run >NIL: <NIL: MB5TEST:build/'ide
do 30 while ~show('P', 'MUIBASIC5.1')
    address command 'Wait 1'
end
address command 'Wait 2'
address 'MUIBASIC5.1'
'BUILDER OPEN'
call b 'NEW'
call b 'ADD LIST'
call b 'SET Entries Anna|Bert|Carla'
call b 'ADD BUTTON'
call b 'ADD GROUP'
call b 'SET Name box'
call b 'CHOOSE list1'
call b 'WRAP'
call tree
call shot 'wrapped'
call b 'UNWRAP'
call tree
call b 'UNDO'
call b 'UNDO'
call tree
call b 'CHOOSE list1'
call b 'DROP 5'
call tree
say 'these do not go:'
call b 'CHOOSE main'
call b 'UP'
call b 'WRAP'
call b 'UNWRAP'
call shot 'message'
call b 'CHOOSE 1'
call b 'DOUBLE'
call b 'DELETE'
call tree
/* the mouse: button1 (line 3) between box (line 4) and its list. MUI does not start to
   drag here, not even in its own example: to be done by hand */
call b 'PREVIEW'
address command 'Wait 1'
call hand 'a400,85 l w5 d20,0 d0,18 w20'
call shot 'dragging'
call hand 'L w40'
call tree
call shot 'dragged'
call b 'CHOOSE list1'
call b 'DROP 3'
call tree
/* the same with a line that is chosen already */
call b 'CHOOSE button1'
address command 'Wait 1'
call hand 'a400,85 l w5 d20,0 d0,18 w20'
call shot 'dragging2'
call hand 'L w40'
call tree
call b 'UNDO'
call tree
call b 'PREVIEW'
'QUIT FORCE'
address command 'Wait 2'
say 'port' show('P', 'MUIBASIC5.1')
exit 0

b:
    parse arg what
    address 'MUIBASIC5.1' 'BUILDER' what
    if rc ~= 0 then say 'rc' rc':' what
    return

tree:
    address 'MUIBASIC5.1' 'BUILDER TREE'
    say result
    return

hand:
    parse arg what
    address command 'MB5TEST:build/hand' what
    return

shot:
    parse arg file
    address command 'Execute MB5TEST:shot' file
    return

syntax:
    say 'line' sigl 'error' rc errortext(rc)
    exit 10
