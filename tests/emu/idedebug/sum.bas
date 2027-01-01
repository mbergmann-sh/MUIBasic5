' Adds four numbers. The sum should be 20, but it is 0. Why?
DATA 2, 4, 6, 8
FOR i=1 TO 4
  READ n
  add total, n
NEXT
OPEN "T:idedebug.txt" FOR OUTPUT AS 1
PRINT #1, total
CLOSE 1
END
SUB add(sum, amount) STATIC
  sum=sum+amuont
END SUB
