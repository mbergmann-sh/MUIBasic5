OPEN "blocks.out" FOR OUTPUT AS #1
FOR a=0 TO 3
  IF a=1 THEN
    PRINT #1,"one"
  ELSEIF a=2 THEN
    PRINT #1,"two"
    IF a>1 THEN
      PRINT #1,"inner"
    END IF
  ELSE
    PRINT #1,"other"
  END IF
  IF a=3 THEN PRINT #1,"end" ELSE PRINT #1,"more"
NEXT
CLOSE
SAVE "blocks.asc",A
SYSTEM
