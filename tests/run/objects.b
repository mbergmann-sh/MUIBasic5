REM CLASS, METHOD, GENERIC, TYPECASE, ATOM, BIND and INVOKE
CLASS Shape
  LONGINT x
  LONGINT y
END CLASS
CLASS Box EXTENDS Shape
  LONGINT w
  STRING nam SIZE 12
END CLASS
CLASS Cube EXTENDS Box
  Shape middle
  ATOM state
END CLASS
CLASS Empty1 EXTENDS Cube
END CLASS
STRUCT Plain
  LONGINT a
  Box b
END STRUCT

GENERIC METHOD Show(CLASS, STRING)
  ON Shape
  ON Box
END GENERIC
GENERIC LONGINT METHOD Meet(CLASS, ATOM, CLASS)
  ON Shape, #:near, Box
  ON Box, #:FAR, Shape
END GENERIC
GENERIC STRING METHOD Text(CLASS)
  ON Shape
END GENERIC
GENERIC LONGINT METHOD Fact(ATOM, LONGINT)
  ON #:fact
END GENERIC

METHOD Show(Shape s, STRING t$)
  PRINT t$; " shape"; s->x; s->y
END METHOD
METHOD Show(Box b, STRING t$)
  IF b->w = 0 THEN
    PRINT t$; " empty box"
    EXIT METHOD
  END IF
  PRINT t$; " box"; b->x; b->w; b->nam
END METHOD
METHOD LONGINT Meet(Shape a, #:near how, Box b)
  Meet = 100 + a->x + b->x
END METHOD
METHOD LONGINT Meet(Box a, #:far how, Shape b)
  Meet = 200 + a->x + b->x
END METHOD
METHOD STRING Text(Shape s)
  Text = "<" + STR$(s->x) + ">"
END METHOD
METHOD LONGINT Fact(#:fact what, LONGINT n)
  IF n < 2 THEN
    Fact = 1
  ELSE
    Fact = n * Fact(what, n - 1)
  END IF
END METHOD

DECLARE CLASS Shape s
DECLARE CLASS Box b, *bp
DECLARE CLASS Cube c
DECLARE CLASS Empty1 e
DECLARE STRUCT Plain p
PRINT SIZEOF(Shape); SIZEOF(Box); SIZEOF(Cube); SIZEOF(Empty1); SIZEOF(Plain)
s->x = 1 : s->y = 2
b->x = 3
c->x = 4 : c->w = 5 : c->nam = "a cube" : c->middle->x = 40
e->x = 6 : e->w = 7 : e->nam = "nothing"
p->b->x = 8 : p->b->w = 9 : p->b->nam = "inside"
Show(s, "1")
Show(b, "2")
Show(c, "3")
Show(e, "4")
CALL Show(p->b, "5")
Show(c->middle, "6")
bp = e
Show(bp, "7")
PRINT Meet(s, #:near, b); Meet(b, #:far, s); Text(c); Text(s); Fact(#:fact, 10)

c->state = #:Open
IF c->state = #:OPEN THEN PRINT "atoms have no case"
ATOM n, list1
PRINT n; (#:a = #:b); (#:a <> #:b)

SUB Kind(Shape o)
  TYPECASE o
    CASE Cube
      PRINT "cube"; o->middle->x;
    CASE Box
      PRINT "box "; o->nam;
    CASE ELSE
      PRINT "other"; o->x;
  END TYPECASE
  TYPECASE o
    CASE Empty1
      PRINT " and empty";
  END TYPECASE
  PRINT
END SUB
Kind(s)
Kind(p->b)
Kind(c)
Kind(e)

SUB Mixed(STRING a$, SINGLE b, SHORTINT i, LONGINT l)
  PRINT a$; b; i; l
END SUB
SUB SINGLE Half(SINGLE x)
  Half = x / 2
END SUB
SUB LONGINT Count(ADDRESS f, LONGINT n) INVOKABLE
  IF n = 0 THEN
    Count = 0
  ELSE
    Count = 1 + INVOKE f(f, n - 1)
  END IF
END SUB
SUB LONGINT Twice(ADDRESS f, LONGINT v)
  Twice = INVOKE f(INVOKE f(v))
END SUB
SUB LONGINT Plus(LONGINT a, LONGINT b)
  Plus = a + b
END SUB
m& = @Mixed
INVOKE m&("all", 1.5, 2, 3)
t$ = "bound"
m1& = BIND(@Mixed, t$, 2.5)
m2& = BIND(@Mixed, "", 1, 70000 - 69999)
t$ = "changed"
INVOKE m1&(4, 500000)
INVOKE m2&(9)
h& = @Half
PRINT INVOKE h&(5); Twice(BIND(@Plus, 10), 1); (@Plus = @Plus); (@Plus = @Half)
PRINT Count(@Count, 20)
ON ERROR GOTO wrong
INVOKE m&(1)
q& = 12
INVOKE q&
ON ERROR GOTO 0
Meet(s, #:far, s)
PRINT "not reached"
END
wrong:
PRINT "error"; ERR
RESUME NEXT
