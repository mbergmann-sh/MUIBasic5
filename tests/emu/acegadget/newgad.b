REM $DIALECT ACE
REM The kinds of GADGET from gadtools.library, clicked by hand.c, see acegadget.script
DIM o$(3), l$(5)
o$(0)="first" : o$(1)="second" : o$(2)="third"
l$(0)="apple" : l$(1)="pear" : l$(2)="plum" : l$(3)="cherry"
OPEN "O",#1,"newgad.out"
WINDOW 1,"GadTools",(10,20)-(610,250),31
LOCATE 20,1 : PRINT "below the gadgets"
GADGET 7,ON,"GadTools",(220,10)-(320,34),BUTTON_KIND
GADGET 8,ON,"",(340,10)-(366,21),CHECKBOX_KIND
GADGET 9,ON,"",(390,10)-(490,24),INTEGER_KIND,GTIN_Number=77
GADGET 10,ON,"Kind",(220,40)-(380,54),CYCLE_KIND,GTCY_Labels=o$()
GADGET 11,ON,"",(220,70)-(380,120),LISTVIEW_KIND,GTLV_Labels=l$(),GTLV_ShowSelected=0
GADGET 12,ON,"",(400,70)-(417,79),MX_KIND,GTMX_Labels=o$(),GTMX_Spacing=4
GADGET 13,ON,"",(400,120)-(560,146),PALETTE_KIND,GTPA_Depth=2
GADGET 14,ON,"",(220,130)-(380,142),SCROLLER_KIND,GTSC_Total=20,GTSC_Visible=5,GTSC_Arrows=16
GADGET 15,ON,"Vol",(220,160)-(480,172),SLIDER_KIND,GTSL_Min=0,GTSL_Max=64,GTSL_Level=5,GTSL_LevelFormat="%2ld",GTSL_MaxLevelLen=2
GADGET 16,ON,"",(390,40)-(560,54),STRING_KIND,GTST_String="word",GTST_MaxChars=40
GADGET 17,ON,"",(10,160)-(160,174),TEXT_KIND,GTTX_Text="only to read",GTTX_Border=1
GADGET 18,ON,"",(500,160)-(560,174),NUMBER_KIND,GTNM_Number=0,GTNM_Border=1
PRINT #1,"made"; ERR
WHILE id<>256
  GADGET WAIT 0
  id=GADGET(1)
  n=n+1
  GADGET SETATTR 18,GTNM_Number=n
  IF id=16 THEN
    PRINT #1,id; CSTR(GADGET(2))
  ELSEIF id=9 THEN
    PRINT #1,id; GADGET(2)
  ELSEIF id=15 THEN
    PRINT #1,id; GADGET(3)>10; GADGET(3)<60
  ELSEIF id=13 THEN
    PRINT #1,id; GADGET(3)>0
  ELSE
    PRINT #1,id; GADGET(3)
  END IF
  IF id=8 THEN GADGET 7,OFF
WEND
PRINT #1,GADGET GETATTR(18,GTNM_Number)=n; GADGET GETATTR(10,GTCY_Active); CSTR(GADGET GETATTR(16,GTST_String))
CLOSE #1 : OPEN "A",#1,"newgad.out"
GADGET SETATTR 17,GTTX_Text="changed"
GADGET SETATTR 15,GTSL_Level=60
GADGET 7,ON
GADGET CLOSE 11
PRINT #1,"changed"; ERR
CLOSE #1 : OPEN "A",#1,"newgad.out"
ON GADGET GOSUB clicked
GADGET ON
WHILE c<1
  SLEEP
WEND
GADGET OFF
PRINT #1,"events"; c
WINDOW CLOSE 1
PRINT #1,"end"; ERR
CLOSE #1
END
clicked:
  c=c+1
  PRINT #1,"event"; GADGET(0); GADGET(1)
RETURN
