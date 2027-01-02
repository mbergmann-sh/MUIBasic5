REM $DIALECT ACE
REM Opens and closes every kind of gadget several times, clicks on nothing
DIM o$(3)
o$(0)="first" : o$(1)="second" : o$(2)="third"
OPEN "O",#1,"allgad.out"
CLOSE #1
WINDOW 1,"All",(10,20)-(310,200),31
FOR i=1 TO 3
  GADGET 1,ON,"Button",(100,10)-(200,24),BUTTON_KIND : GADGET CLOSE 1 : n=1 : GOSUB done
  GADGET 1,ON,"Check",(100,10)-(126,21),CHECKBOX_KIND : GADGET CLOSE 1 : n=2 : GOSUB done
  GADGET 1,ON,"Number",(100,10)-(200,24),INTEGER_KIND,GTIN_Number=5 : GADGET CLOSE 1 : n=3 : GOSUB done
  GADGET 1,ON,"List",(100,20)-(200,80),LISTVIEW_KIND,GTLV_Labels=o$() : GADGET CLOSE 1 : n=4 : GOSUB done
  GADGET 1,ON,"Radio",(100,10)-(117,19),MX_KIND,GTMX_Labels=o$() : GADGET CLOSE 1 : n=5 : GOSUB done
  GADGET 1,ON,"Number",(100,10)-(200,24),NUMBER_KIND,GTNM_Number=5 : GADGET CLOSE 1 : n=6 : GOSUB done
  GADGET 1,ON,"Cycle",(100,10)-(200,24),CYCLE_KIND,GTCY_Labels=o$() : GADGET CLOSE 1 : n=7 : GOSUB done
  GADGET 1,ON,"Colour",(100,10)-(200,34),PALETTE_KIND,GTPA_Depth=2 : GADGET CLOSE 1 : n=8 : GOSUB done
  GADGET 1,ON,"Scroller",(100,10)-(200,22),SCROLLER_KIND,GTSC_Total=9,GTSC_Arrows=16 : GADGET CLOSE 1 : n=9 : GOSUB done
  GADGET 1,ON,"Slider",(100,10)-(200,22),SLIDER_KIND,GTSL_Level=3 : GADGET CLOSE 1 : n=11 : GOSUB done
  GADGET 1,ON,"String",(100,10)-(200,24),STRING_KIND,GTST_String="word" : GADGET CLOSE 1 : n=12 : GOSUB done
  GADGET 1,ON,"Text",(100,10)-(200,24),TEXT_KIND,GTTX_Text="word" : GADGET CLOSE 1 : n=13 : GOSUB done
NEXT
WINDOW CLOSE 1
END
done:
  OPEN "A",#1,"allgad.out" : PRINT #1,i;n : CLOSE #1
RETURN
