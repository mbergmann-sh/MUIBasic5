COMMON a,b$,c()
PRINT #1,"chain2";a;b$;c(3);lost
lost=5:q=1.5
PRINT #1,q
CHAIN "chain3.bas",,ALL
