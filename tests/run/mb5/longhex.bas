' constants as in QBasic, and bits of a LONG
PRINT &HFFFF; &HFFFF&; &H10000; &H0000FFFF; &H80000000; &H1F&
a& = &HFFFF0000
PRINT HEX$(a& AND &HFF0000&); " "; HEX$(NOT a&); 100000 MOD 7
