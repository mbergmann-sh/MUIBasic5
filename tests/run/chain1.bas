REM CHAIN, COMMON and MERGE
COMMON a,b$,c()
OPEN "chain.out" FOR OUTPUT AS #1
DIM c(3)
a=1:b$="two":c(3)=3:lost=4
DEFINT q
CHAIN "chain2.bas"
PRINT #1,"not here"
