REM PRINT USING
ON ERROR GOTO fail
OPEN "using.out" FOR OUTPUT AS #1
PRINT #1,USING "#.##^^^^";1234.5;0;-.00123
PRINT #1,USING "+.##^^^^";1234.5;-1
PRINT #1,USING "###.##^^^^";1234567#
PRINT #1,USING "##.##+";1.5;-1.5
PRINT #1,USING ".##";.5;1.5;-.5
PRINT #1,USING "$$###.##";-5;1234.5
PRINT #1,USING "**$###.##-";-5
PRINT #1,USING "**###";-5;123456
PRINT #1,USING "#####,";1234567;12
PRINT #1,USING "##,##";1234
PRINT #1,USING "# and \ \, !";1;"abcd";"xy";2;"e";"f"
PRINT #1,USING "no field";1
PRINT #1,USING "";1
PRINT #1,USING "##";"text"
PRINT #1,USING "!";5
PRINT #1,USING "!";""
PRINT #1,USING "&x";"";"ab"
PRINT #1,USING "##";1,2;3,
PRINT #1,"next"
PRINT #1,USING "##.#";1;
PRINT #1,"same"
PRINT #1,USING "_##";3
PRINT #1,USING "#########################";1
CLOSE #1
SYSTEM
fail:
PRINT #1," error";ERR
RESUME NEXT
