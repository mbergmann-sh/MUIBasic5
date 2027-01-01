' TYPE, DIM ... AS, bounds with TO
DEFINT A-Z
CONST ROWS = 5, WIDE = 6
TYPE Place
  X AS INTEGER
  Y AS SINGLE
END TYPE
TYPE Bar
  Length AS INTEGER     ' a comment

  Shade AS LONG
  Text AS STRING * WIDE
  Where AS Place
END TYPE
DIM SHARED Bars(1 TO ROWS) AS Bar, Copy(1 TO ROWS) AS Bar
DIM One AS Bar, Total AS DOUBLE, Title AS STRING, Names(2 TO 3, -1 TO 1) AS STRING * 3
DIM whole AS LONG, plain(3)
FOR i = 1 TO ROWS
  Bars(i).Length = i * 2
  Bars(i).Shade = i * 70000
  Bars(i).Text = STRING$(i, "*")
  Bars(i).Where.X = -i
  Bars(i).Where.Y = i + .5
NEXT
PRINT Bars(2).Length; Bars(3).Shade; "["; Bars(4).Text; "]"; Bars(5).Where.X; Bars(5).Where.Y
' the whole record
One = Bars(3)
Copy(1) = One
Copy(2) = Copy(1)
PRINT One.Length; One.Where.Y; Copy(2).Shade; "["; Copy(2).Text; "]"
SWAP Bars(1), Bars(5)
PRINT Bars(1).Length; Bars(1).Text; Bars(5).Length; Bars(5).Text; Bars(5).Where.X
' strings with a fixed length are filled with blanks or cut
One.Text = "much too long": PRINT "["; One.Text; "]"; LEN(One.Text)
LSET One.Text = "ab": PRINT "["; One.Text; "]"
RSET One.Text = "ab": PRINT "["; One.Text; "]"
MID$(One.Text, 2, 2) = "xy": PRINT "["; One.Text; "]"
IF One.Text = " xy ab" THEN PRINT "same"
READ One.Text, Names(2, -1), One.Length
PRINT "["; One.Text; "]"; Names(2, -1); "]"; One.Length
DATA one, four, 44
PRINT LEN(One); LEN(Title); LEN(Names(3, 0))
' types of variables
Total = 1 / 3: PRINT Total
whole = 100000: PRINT whole * 2
Title = "text": PRINT Title; LEN(Title)
' bounds
PRINT LBOUND(Bars); UBOUND(Bars); LBOUND(Names, 1); UBOUND(Names, 1); LBOUND(Names, 2); UBOUND(Names, 2)
DIM box(3 TO 4, 3 TO 5), deep(-2 TO 2), mixed(2, 1 TO 2)
FOR i = 3 TO 4: FOR j = 3 TO 5: box(i, j) = i * 10 + j: NEXT j, i
PRINT box(3, 3); box(4, 3); box(3, 5); box(4, 5)
FOR i = -2 TO 2: deep(i) = i: NEXT
PRINT deep(-2); deep(2); LBOUND(deep)
mixed(0, 1) = 7: mixed(2, 2) = 9: PRINT mixed(0, 1); mixed(2, 2); mixed(1, 1)
ON ERROR GOTO handler
PRINT Bars(0).Length
PRINT Bars(6).Length
PRINT box(2, 3)
PRINT deep(-3)
PRINT mixed(0, 0)
mixed(3, 1) = 1
' records and SUBs
Change Bars(2), One, 3
PRINT Bars(2).Length; Bars(2).Text; One.Length
Show Bars(), 2
Share
PRINT One.Length; One.Where.X
END
handler: PRINT "error"; ERR: RESUME NEXT

SUB Change (a AS Bar, b AS Bar, n AS INTEGER) STATIC
  DIM inner AS Bar
  inner = a
  a = b
  b = inner
  a.Length = a.Length + n
  a.Text = "new"
END SUB

SUB Show (few() AS Bar, n) STATIC
  PRINT few(n).Length; few(n).Text; UBOUND(few)
END SUB

SUB Share STATIC
  SHARED One AS Bar
  One.Length = 99
  One.Where.X = 98
  Title = 5     ' not the one of the main program
  PRINT Title
END SUB
