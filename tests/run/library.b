DECLARE FUNCTION LONGINT Sum(a&,b&) LIBRARY one
DECLARE FUNCTION Short%(a$) LIBRARY
LIBRARY two
LIBRARY "three.library"
x& = Sum(1,2)
PRINT x&
PRINT Short%("abc") <> -42
CALL Ofthree(2)
Plain(1,2)
LIBRARY CLOSE two
LIBRARY CLOSE "three.library"
LIBRARY CLOSE
