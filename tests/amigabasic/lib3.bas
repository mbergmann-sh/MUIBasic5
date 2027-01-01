' Made by tests/amigabasic/mkprobe4.py.
ON ERROR GOTO fail
OPEN "lib3.out" FOR OUTPUT AS #1
e%=0:LIBRARY "graphics.library"
PRINT #1,"LIBRARY 'graphics.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:LIBRARY "exec.library"
PRINT #1,"LIBRARY 'exec.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:Draw&=5
PRINT #1,"Draw&=5 =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:y&=Draw&
PRINT #1,"y&=Draw& =>";e%;y&
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:OPEN "intuition.bmap" FOR OUTPUT AS #2:PRINT #2,"Myintuition";CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY "intuition.library"
PRINT #1,"OPEN 'intuition.bmap' FOR OUTPUT AS #2:PRINT #2,'Myintuition';CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY 'intuition.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:OPEN "dos.bmap" FOR OUTPUT AS #2:PRINT #2,"Mydos";CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY "dos.library"
PRINT #1,"OPEN 'dos.bmap' FOR OUTPUT AS #2:PRINT #2,'Mydos';CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY 'dos.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:OPEN "layers.bmap" FOR OUTPUT AS #2:PRINT #2,"Mylayers";CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY "layers.library"
PRINT #1,"OPEN 'layers.bmap' FOR OUTPUT AS #2:PRINT #2,'Mylayers';CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY 'layers.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:OPEN "icon.bmap" FOR OUTPUT AS #2:PRINT #2,"Myicon";CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY "icon.library"
PRINT #1,"OPEN 'icon.bmap' FOR OUTPUT AS #2:PRINT #2,'Myicon';CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY 'icon.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
e%=0:OPEN "diskfont.bmap" FOR OUTPUT AS #2:PRINT #2,"Mydiskfont";CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY "diskfont.library"
PRINT #1,"OPEN 'diskfont.bmap' FOR OUTPUT AS #2:PRINT #2,'Mydiskfont';CHR$(0);CHR$(255);CHR$(226);CHR$(0);:CLOSE #2:LIBRARY 'diskfont.library' =>";e%
CLOSE #1:OPEN "lib3.out" FOR APPEND AS #1
CLOSE #1
SYSTEM
fail:e%=ERR:RESUME NEXT
