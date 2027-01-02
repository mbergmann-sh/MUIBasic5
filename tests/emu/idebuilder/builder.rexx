/* MUIBasic5 - M8: a program with two windows, a list and a menu comes from the
   builder alone; making it again leaves the code of the user as it is */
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
say 'open' rc
/* by hand: a button, an x behind its name, and both taken back */
call hand 'a176,104 l L w25'
call hand 'a731,64 l L w10 k50 w10 k68 w15'
call tree
call hand 'a544,28 l L w25'
call tree
call hand 'a544,28 l L w25'
call tree
call b 'NEW'
call b 'SET Title Names'
call b 'SET OnClose *QUIT'
call b 'ADD LIST'
call b 'SET Name names'
call b 'SET Entries Anna|Bert|Carla'
call b 'SET OnDoubleClick ShowInfo'
call b 'ADD GROUP'
call b 'SET Direction horizontal'
call b 'ADD LABEL'
call b 'SET Text Name'
call b 'ADD STRING'
call b 'SET Name entry'
call b 'SET OnEnter AddName'
call b 'CHOOSE main'
call b 'ADD GROUP'
call b 'SET Direction horizontal'
call b 'ADD BUTTON'
call b 'SET Name add'
call b 'SET Text _Add'
call b 'SET OnClick AddName'
call b 'ADD BUTTON'
call b 'SET Text _Info'
call b 'SET OnClick ShowInfo'
call b 'ADD ITEM'
call b 'SET Name loud'
call b 'SET Title Loud'
call b 'SET Checkable 1'
call b 'ADD SEPARATOR'
call b 'ADD ITEM'
call b 'SET Name quit'
call b 'SET Title Quit'
call b 'SET Key Q'
call b 'SET OnChoose *QUIT'
call b 'ADD WINDOW'
call b 'SET Name info'
call b 'SET Title Info'
call b 'ADD TEXT'
call b 'SET Name infotext'
call b 'ADD BUTTON'
call b 'SET Text _Close'
call b 'SET OnClick *CLOSE'
call tree
call b 'UP'
call tree
call b 'UNDO'
call b 'DOUBLE'
call b 'DELETE'
call tree
call b 'CHOOSE names'
call b 'PREVIEW'
address command 'Wait 2'
call shot 'builder'
call b 'PREVIEW'
call b 'SAVE MB5TEST:idebuilder/made.mbgui'
call b 'PROGRAM'
call into 'REM Fill lists and so on here', 'MUIListInsert names, "Doris"'
call into 'SUB AddName', 'MUIListInsert names, MUIGetString(entry) : PRINT "add"; MUIListCount(names)'
call into 'SUB ShowInfo', 'PRINT "info "; MUIListEntry(names, MUIListActive(names)) : MUIWindowOpen info'
'TEXT'; mine = result
call b 'PROGRAM'
'TEXT'
say 'own code stays' (result == mine)
call b 'CHOOSE infotext'
call b 'SET Text hello'
call b 'PROGRAM'
'TEXT'
say 'hello is in' (pos('"hello"', result) > 0) 'own code' (pos('Doris', result) > 0) (pos('"info "', result) > 0)
'SAVE'
say 'save' rc
'COMPILE MB5TEST:idebuilder/made'
do 60 while busy()
    address command 'Wait 1'
end
'RESULT'; say 'compile' result
'STATUS'; say result
call shot 'editor'

/* now the program itself */
address command 'Run >NIL: <NIL: MB5TEST:idebuilder/made >MB5TEST:idebuilder/made.txt'
address command 'Wait 8'
call shot 'program1'
address command 'Status'
call hand 'a30,42 l L w20'                  /* the second name */
call hand 'a90,-44 l L w20 k34 k24 k19 k32 w10 k68 w30'   /* dora, RETURN */
call hand 'a-35,-25 l L w50'                /* Info */
call shot 'program'
call hand 'k51 w50'                         /* C for Close */
call hand 'a8,5 l L w80'
address command 'Type MB5TEST:idebuilder/made.txt'
address command 'Type MB5TEST:idebuilder/made.mbgui'
address 'MUIBASIC5.1' 'QUIT FORCE'
address command 'Wait 2'
say 'port' show('P', 'MUIBASIC5.1')
exit 0

busy:
    address 'MUIBASIC5.1' 'BUSY'
    return result = 1

b:
    parse arg what
    address 'MUIBASIC5.1' 'BUILDER' what
    if rc ~= 0 then say 'rc' rc':' what
    return

tree:
    address 'MUIBASIC5.1' 'BUILDER TREE'
    say result
    return

/* types a line behind the one with text */
into:
    parse arg text, new
    address 'MUIBASIC5.1' 'GOTO 1 1'
    address 'MUIBASIC5.1' 'FIND "'text'"'
    if rc ~= 0 then say 'not found:' text
    address 'MUIBASIC5.1' 'CURSOR'
    parse var result line .
    address 'MUIBASIC5.1' 'GOTO' line + 1 1
    new = quoted(new)
    address 'MUIBASIC5.1' 'TYPE "'new'" LINE'
    if rc ~= 0 then say 'not typed:' new
    return

quoted:
    parse arg rest
    out = ''
    do while pos('"', rest) > 0
        parse var rest part '"' rest
        out = out || part || '*"'
    end
    return out || rest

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
