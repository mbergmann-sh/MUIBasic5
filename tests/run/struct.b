REM STRUCT, ALLOC, CSTR and random files with structures
STRUCT Pt
  SHORTINT x
  SHORTINT y
END STRUCT
STRUCT Item
  BYTE flag
  STRING nam SIZE 9
  LONGINT vals SIZE 3
  SINGLE part
  Pt at
  Pt corner SIZE 2
  Pt *other
  Item *nxt
END STRUCT
DECLARE STRUCT Item a, *p
DECLARE STRUCT Pt q
PRINT SIZEOF(Pt); SIZEOF(Item); SIZEOF(a); a->flag; a->part; "["; a->nam; "]"
a->nam = "longer than nine"
a->flag = 200
a->vals(2) = 123456
a->part = 1.5
a->at->x = -3
a->corner(1)->y = 77
a->other = q
a->other->y = 9
PRINT a->nam; a->flag; a->vals(0); a->vals(2); a->part; a->at->x; a->corner(1)->y; q->y
++a->at->x
--a->vals(2)
a->part = a->part * a->at->x + LEN(a->nam)
PRINT a->at->x; a->vals(2); a->part; @a->vals - a; @a->corner(1)->y - a

' a list
FOR i = 1 TO 3
  p = ALLOC(SIZEOF(Item))
  p->nam = "item" + STR$(i)
  p->nxt = a->nxt
  a->nxt = p
NEXT
p = a->nxt
WHILE p
  PRINT p->nam; " ";
  p = p->nxt
WEND
PRINT

' in a SUB
SUB Move(Pt w, SHORTINT d)
  DECLARE STRUCT Pt own
  SHARED a
  own->x = own->x + d
  w->x = own->x
  a->flag = d
END SUB
Move(q, 5)
Move(q, 6)
PRINT q->x; a->flag

' memory
ADDRESS m
m = ALLOC(20, 7)
POKEL m, &H41424300
PRINT CSTR(m); PEEK(m + 1); PEEKW(m); *&m; *%m
*%m := 20000
*!(m + 4) := .25
PRINT PEEKW(m); *!(m + 4)
FREE m
FREE 0

' a file
OPEN "R", #1, "struct.tmp"
FOR i = 1 TO 3
  q->x = i: q->y = i * i
  PUT #1, q
NEXT
GET #1, q, 2
PRINT q->x; q->y; LOC(1) \ SIZEOF(Pt); LOF(1)
GET #1, q
PRINT q->x; q->y
CLOSE #1
KILL "struct.tmp"

ON ERROR GOTO bad
CLEAR ALLOC
DECLARE STRUCT Item *nowhere
PRINT nowhere->flag
a->vals(3) = 1
a->flag = 256
FREE 12346
END
bad:
  PRINT "error"; ERR
  RESUME NEXT
