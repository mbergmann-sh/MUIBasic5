"""Makes windows.bas, text.bas, events.bas, objects.bas, sound.bas and nowindow.bas: what
AmigaBASIC does where the manual is silent. Every line of the result has the
statement, the error number and the values asked for."""
import os
HERE = os.path.dirname(os.path.abspath(__file__))

def write(name, lines, subs=()):
    head = ["' Made by tests/amigabasic/mkprobe.py.", "ON ERROR GOTO fail",
            f'OPEN "{name}.out" FOR OUTPUT AS #1']
    tail = ["CLOSE #1", "SYSTEM", *subs, "fail:e%=ERR:RESUME NEXT"]
    lines = [x for i, line in enumerate(lines) for x in
             ([f'CLOSE #1:OPEN "{name}.out" FOR APPEND AS #1', line] if i % 12 == 11 else [line])]
    with open(os.path.join(HERE, name + ".bas"), "w", newline="\n") as f:
        f.write("\n".join(head + lines + tail) + "\n")

def t(statement, *values, label=None):
    """One statement, then its error and some values."""
    label = (label or statement).replace('"', "'")
    return f'e%=0:{statement}\nPRINT #1,"{label} =>";e%' + "".join(";" + v for v in values)

# The structures Window, RastPort and Screen as in the include files.
WIN = ["w&=WINDOW(7):r&=WINDOW(8)",
  'PRINT #1,"  place";PEEKW(w&+4);PEEKW(w&+6);PEEKW(w&+8);PEEKW(w&+10);" flags ";HEX$(PEEKL(w&+24));" idcmp ";HEX$(PEEKL(w&+82));" limits";PEEKW(w&+16);PEEKW(w&+18);PEEKW(w&+20);PEEKW(w&+22)',
  'PRINT #1,"  border";PEEK(w&+54);PEEK(w&+55);PEEK(w&+56);PEEK(w&+57);" inner";PEEKW(w&+112);PEEKW(w&+114);" WINDOW";WINDOW(0);WINDOW(1);WINDOW(2);WINDOW(3);WINDOW(6)',
  'PRINT #1,"  pens";PEEK(r&+25);PEEK(r&+26);PEEK(r&+27);" mode";PEEK(r&+28);',
  'PRINT #1," ptsz";PEEK(r&+29);" flags ";HEX$(PEEKW(r&+32));" line ";HEX$(PEEKW(r&+34));" at";PEEKW(r&+36);PEEKW(r&+38);" font";PEEKW(r&+58);PEEKW(r&+60);PEEKW(r&+62);" area";SGN(PEEKL(r&+8));SGN(PEEKL(r&+12));SGN(PEEKL(r&+16))',
  "RETURN"]
SCR = ["s&=PEEKL(WINDOW(7)+46):c&=PEEKL(PEEKL(s&+48)+4)",
  'PRINT #1,"  screen";PEEKW(s&+8);PEEKW(s&+10);PEEKW(s&+12);PEEKW(s&+14);" mode ";HEX$(PEEKW(s&+76));" depth";PEEK(s&+189);" bar";PEEK(s&+30);" colours";',
  'FOR i%=0 TO 7:PRINT #1," ";HEX$(PEEKW(c&+2*i%));:NEXT:PRINT #1,', "RETURN"]

w = ["GOSUB look:GOSUB scr"]
for s in ['WINDOW 2,"a",(20,40)-(220,120),15', 'WINDOW 3,"b",(20,40)-(220,120),31',
          'WINDOW 4,"c",(20,40)-(220,120),0', 'WINDOW 5,,(20,40)-(220,120)',
          'WINDOW 6,"d"', 'WINDOW 4,"new",(30,50)-(130,90),15', 'WINDOW 4',
          'WINDOW 4,"other"', 'WINDOW OUTPUT 2']:
    w += [t(s), "GOSUB look"]
w += [t("WINDOW CLOSE 2", "WINDOW(0)", "WINDOW(1)"), t("WINDOW CLOSE 2", "WINDOW(1)", label="again"),
      t("WINDOW 2", "WINDOW(1)", label="WINDOW 2 once more"), "GOSUB look",
      "WINDOW CLOSE 2:WINDOW CLOSE 3:WINDOW CLOSE 4:WINDOW CLOSE 5:WINDOW CLOSE 6",
      'PRINT #1,"all closed";WINDOW(0);WINDOW(1)']
for s in ['WINDOW 0,"a",(0,20)-(50,50)', 'WINDOW -1,"a",(0,20)-(50,50)',
          'WINDOW 200,"a",(0,20)-(50,50)', 'WINDOW 2,"a",(50,50)-(0,20)',
          'WINDOW 2,"a",(0,20)-(2,22)', 'WINDOW 2,"a",(-5,20)-(50,50)',
          'WINDOW 2,"a",(0,20)-(617,206)', 'WINDOW 2,"a",(0,20)-(631,50),0',
          'WINDOW 2,"a",(0,20)-(50,50),32', 'WINDOW 2,"a",(0,20)-(50,50),-1',
          'WINDOW 2,"a",(0,20)-(50,50),15,3']:
    w += [t(s, "WINDOW(1)", "WINDOW(2)", "WINDOW(3)"), "IF e%=0 AND WINDOW(1)<>1 THEN WINDOW CLOSE WINDOW(1)"]
for s in ["SCREEN 0,320,200,1,1", "SCREEN 5,320,200,1,1", "SCREEN 1,0,200,1,1", "SCREEN 1,641,200,1,1",
          "SCREEN 1,320,0,1,1", "SCREEN 1,320,200,0,1", "SCREEN 1,320,200,6,1", "SCREEN 1,320,200,1,0",
          "SCREEN 1,320,200,1,5", "SCREEN CLOSE 1", "SCREEN 1,320,200,3,1"]:
    w.append(t(s))
w += [t('WINDOW 2,"s",,15,1'), "GOSUB look:GOSUB scr", t("PALETTE 1,1,.5,.25"), t("PALETTE 2,.03,.04,.99"),
      t("PALETTE 3,1.1,0,0"), t("PALETTE 8,1,1,1"), t("PALETTE 32,1,1,1"), t("PALETTE -1,1,1,1"), "GOSUB scr",
      t("PSET (1,1),7", "POINT(1,1)"), t("PSET (1,1),8", "POINT(1,1)"), t("SCREEN CLOSE 1", label="close with window"),
      'PRINT #1,"then";WINDOW(0);WINDOW(1);WINDOW(2)', "WINDOW CLOSE 2", t("SCREEN CLOSE 1", label="close again"),
      t("SCREEN 2,640,400,2,4"), t('WINDOW 2,,,0,2'), "GOSUB look:GOSUB scr", "WINDOW CLOSE 2:SCREEN CLOSE 2",
      t("SCREEN 3,640,256,2,2"), t('WINDOW 2,"s",(0,0)-(631,240),15,3'), t('WINDOW 2,"s",,31,3'),
      "GOSUB look:GOSUB scr", "WINDOW CLOSE 2:SCREEN CLOSE 3"]
write("windows", w, ["look:", *WIN, "scr:", *SCR])

write("nowindow", [t("WINDOW CLOSE 1", "WINDOW(0)", "WINDOW(1)", "WINDOW(2)"), t('PRINT "x"', label="PRINT without window"),
      t("PSET (1,1)", "POINT(1,1)", label="PSET without window"), t("WINDOW 1", "WINDOW(1)", "WINDOW(2)", "WINDOW(3)")])

g = ['WINDOW 2,"t",(20,40)-(220,120),16', "DIM one%(0),two%(1),three%(2),f!(3),g%(40)"]
for c in range(6):
    g.append(t(f"PSET ({c},0),{c}", f"POINT({c},0)"))
for s, v in [("PSET (7,0),-1", "POINT(7,0)"), ("PRESET (1,0)", "POINT(1,0)"), ("LINE (0,2)-(9,2),4", "POINT(5,2)"),
             ("CIRCLE (30,30),5,4", "POINT(35,30)"), ("COLOR 4", "WINDOW(6)"), ("COLOR -1", "WINDOW(6)"),
             ("COLOR 1,4", "WINDOW(6)"), ("COLOR 1,0", "WINDOW(6)"), ("PSET (40000,1)", "0"), ("PSET (32768,1)", "0"),
             ("PATTERN &HFFFF,one%", "0"), ("PATTERN &HFFFF,two%", "0"), ("PATTERN &HFFFF,three%", "0"),
             ("PATTERN &HFFFF,f!", "0"), ("PATTERN 65535", "0"), ("PATTERN 65536", "0")]:
    g.append(t(s, v))
g += ["CLS:LINE (0,0)-(20,8),2,bf:PATTERN &HF0F0:LINE (0,1)-(15,1):PATTERN &HFFFF",
      'PRINT #1,"gaps in a line";POINT(0,1);POINT(5,1)', "CLS:FOR i%=1 TO 25:AREA (i%*4,20+(i% AND 1)*10):NEXT",
      t("AREAFILL", "POINT(80,25)", "POINT(84,25)", "POINT(92,25)", label="25 points"),
      "CLS:CIRCLE (100,40),300:CIRCLE (30000,30000),30000:CIRCLE (50,40),9:PRINT #1,e%",
      t("PUT (0,0),g%", label="PUT of zeros"), t("SCROLL (0,0)-(500,500),1,1"),
      # text
      'CLS:PRINT #1,"cls";WINDOW(4);WINDOW(5);POS(0);CSRLIN', "GOSUB rp"]
for s in ['PRINT "ab";', "PRINT", 'PRINT "a","b";', 'PRINT TAB(5);"x";', 'PRINT CHR$(9);"x";', 'PRINT CHR$(8);',
          "PRINT CHR$(13);", 'PRINT "x";CHR$(10);', "LOCATE 3,4", "LOCATE 1", "LOCATE ,5", "LOCATE 50,2", "LOCATE 3,70",
          "LOCATE 0,1", "LOCATE 1,0"]:
    g.append(t(s, "WINDOW(4)", "WINDOW(5)", "POS(0)", "CSRLIN"))
g += [t('CLS:PRINT STRING$(24,"M");', "WINDOW(4)", "WINDOW(5)", "POS(0)", "CSRLIN", label="24 M"),
      t('PRINT "M";', "WINDOW(4)", "WINDOW(5)", "POS(0)", "CSRLIN", label="25th"),
      t('PRINT "MM";', "WINDOW(4)", "WINDOW(5)", "POS(0)", "CSRLIN", label="27th"),
      t('PRINT STRING$(30,"M")', "WINDOW(4)", "WINDOW(5)", "POS(0)", "CSRLIN", label="57th"),
      t("WIDTH 10", "0"), t('CLS:PRINT "abcdefghijklmno";', "WINDOW(4)", "WINDOW(5)", "POS(0)", "CSRLIN", label="width 10"),
      "WIDTH 255", "CLS:FOR i%=1 TO 9:PRINT i%:NEXT", 'PRINT #1,"9 lines";WINDOW(4);WINDOW(5);CSRLIN',
      "FOR i%=10 TO 12:PRINT i%:NEXT", 'PRINT #1,"12 lines";WINDOW(4);WINDOW(5);CSRLIN', "GOSUB show",
      "CLS:COLOR 2,3:FOR i%=1 TO 11:PRINT i%:NEXT:COLOR 1,0", "GOSUB show",
      "LOCATE 2,2:CLS:PSET (50,50):PRINT #1,\"after PSET\";WINDOW(4);WINDOW(5):PRINT \"a\";",
      'PRINT #1,"and text";WINDOW(4);WINDOW(5)', "PSET STEP(1,1):PRINT #1,POINT(51,51)"]
write("text", g, ["rp:", *WIN, "show:FOR y%=56 TO 80:a$=\"\":FOR x%=0 TO 29:a$=a$+CHR$(46+POINT(x%,y%)+(POINT(x%,y%)>0)*-2):NEXT:PRINT #1,a$:NEXT:RETURN"])

ev = ['PRINT #1,"start";MOUSE(0);MOUSE(1);MENU(0);MENU(1);STICK(0);STICK(1);STICK(2);STICK(3);STRIG(0);STRIG(1);STRIG(2);STRIG(3)']
for s in ["ON TIMER(0) GOSUB tick", "ON TIMER(86400) GOSUB tick", "ON TIMER(.5) GOSUB tick", "a%=MOUSE(7)", "a%=MENU(2)",
          "a%=STICK(4)", "a%=STRIG(4)", 'MENU 0,0,1,"a"', 'MENU 11,0,1,"a"', 'MENU 1,20,1,"a"', 'MENU 1,0,3,"a"',
          'MENU 1,0,1,"a"', 'MENU 1,1,1,"b"', "MENU 1,1,0", "MENU 5,3,1", "MENU RESET"]:
    ev.append(t(s))
ev += ["n%=0:TIMER ON:z=TIMER:WHILE TIMER<z+2.3:WEND:TIMER OFF", 'PRINT #1,"ticks in 2.3 s at .5";n%',
       "n%=0:ON TIMER(1) GOSUB tick:TIMER ON:z=TIMER:WHILE TIMER<z+1.5:WEND:TIMER STOP:k%=n%:WHILE TIMER<z+4.5:WEND",
       "m%=n%:TIMER ON:a=1:a=2:a=3", 'PRINT #1,"stop";k%;m%;n%:TIMER OFF',
       "n%=0:TIMER OFF:z=TIMER:WHILE TIMER<z+2.2:WEND:TIMER ON:a=1:a=2", 'PRINT #1,"off forgets";n%',
       "n%=0:ON TIMER(1) GOSUB slow:z=TIMER:WHILE TIMER<z+4.6:WEND:TIMER OFF", 'PRINT #1,"slow routine";n%',
       "n%=0:ON TIMER(1) GOSUB tick:TIMER ON:z=TIMER:SLEEP:TIMER OFF", 'PRINT #1,"sleep";n%;INT(TIMER-z+.5)',
       "n%=0:ON TIMER(1) GOSUB 0:TIMER ON:z=TIMER:WHILE TIMER<z+1.5:WEND:TIMER OFF", 'PRINT #1,"gosub 0";n%',
       'n%=0:ON TIMER(1) GOSUB tick:TIMER ON:d!=TIMER:CALL wait2(d!):PRINT #1,"in a sub";n%:TIMER OFF']
write("events", ev, ["tick:n%=n%+1:RETURN", "slow:n%=n%+1:q=TIMER:WHILE TIMER<q+1.4:WEND:RETURN",
      "SUB wait2(s!) STATIC", "WHILE TIMER<s!+2.3:WEND", "END SUB"])

o = ['WINDOW 2,"o",(20,40)-(220,120),16',
     'a$=MKL$(0)+MKL$(0)+MKL$(2)+MKL$(16)+MKL$(8)+MKI$(24)+MKI$(3)+MKI$(0)',
     'FOR i%=1 TO 8:a$=a$+MKI$(-1):NEXT:FOR i%=1 TO 8:a$=a$+MKI$(-256):NEXT']
for s in ["OBJECT.ON 1", "OBJECT.X 1,5", "a=OBJECT.X(1)", "OBJECT.SHAPE 0,a$", 'OBJECT.SHAPE 1,"abc"', "OBJECT.SHAPE 1,a$",
          "OBJECT.SHAPE 2,1", "OBJECT.SHAPE 3,9", "OBJECT.SHAPE 2,1"]:
    o.append(t(s))
STATE = ["OBJECT.X(1)", "OBJECT.Y(1)", "OBJECT.VX(1)", "OBJECT.VY(1)", "POINT(OBJECT.X(1)+2,OBJECT.Y(1)+2)", "COLLISION(0)"]
WAIT = "z=TIMER:WHILE TIMER<z+{}:WEND"
o.append('PRINT #1,"fresh";' + ";".join(STATE))
for s, sec in [("OBJECT.X 1,50:OBJECT.Y 1,20", 0), ("OBJECT.ON 1", .3), ("OBJECT.VX 1,20", .5), ("OBJECT.START 1", 1),
               ("OBJECT.STOP 1", .5), ("OBJECT.AX 1,10:OBJECT.START 1", 1), ("OBJECT.OFF 1", .5), ("OBJECT.ON 1", .5),
               ("OBJECT.VX 1,100", 3)]:
    o += [t(s), WAIT.format(sec) if sec else "REM", 'PRINT #1,"  then";' + ";".join(STATE)]
o += ['PRINT #1,"border";COLLISION(0);COLLISION(-1);COLLISION(1);COLLISION(0);COLLISION(1)',
      "OBJECT.AX 1,0:OBJECT.X 1,20:OBJECT.Y 1,20:OBJECT.X 2,60:OBJECT.Y 2,22:OBJECT.VX 1,40:OBJECT.VX 2,0:OBJECT.VY 2,0:OBJECT.ON:OBJECT.START",
      WAIT.format(2), 'PRINT #1,"two";OBJECT.X(1);OBJECT.VX(1);OBJECT.X(2);COLLISION(0);COLLISION(1);COLLISION(2);COLLISION(0)',
      "n%=0:ON COLLISION GOSUB bump:COLLISION ON:OBJECT.X 1,20:OBJECT.VX 1,40:OBJECT.START", WAIT.format(2),
      'PRINT #1,"event";n%;OBJECT.X(1)', "COLLISION OFF:OBJECT.HIT 1,0,0:OBJECT.HIT 2,0,0:OBJECT.X 1,20:OBJECT.VX 1,40:OBJECT.START", WAIT.format(3),
      'PRINT #1,"no hits";OBJECT.X(1);OBJECT.X(2);COLLISION(0)']
for s in ["OBJECT.PRIORITY 1,3", "OBJECT.PLANES 1,1,2", "OBJECT.CLIP (10,10)-(90,70)", "OBJECT.VX 1,40000",
          "a=OBJECT.VX(9)", "OBJECT.CLOSE 1", "OBJECT.X 1,1", "OBJECT.CLOSE", "OBJECT.CLOSE 1"]:
    o.append(t(s))
write("objects", o, ["bump:n%=n%+1:c%=COLLISION(0):d%=COLLISION(c%):RETURN"])

s_ = ["DIM w%(255),v%(100),x!(255)"]
for s in ["SOUND 440,1", "SOUND 19,1", "SOUND 20,1", "SOUND 15000,1", "SOUND 15001,1", "SOUND 440,-1", "SOUND 440,0",
          "SOUND 440,77", "SOUND 440,78", "SOUND 440,1,-1", "SOUND 440,1,255", "SOUND 440,1,256", "SOUND 440,1,100,4",
          "SOUND 440,1,100,-1", "SOUND 440,1,,3", "SOUND WAIT", "SOUND RESUME", "WAVE 0,SIN", "WAVE 4,SIN", "WAVE 0,w%",
          "WAVE 0,v%", "WAVE 0,x!"]:
    s_.append(t(s))
s_ += ["z=TIMER:FOR i%=1 TO 5:SOUND 440,1:NEXT:SOUND 440,0:PRINT #1,\"does not wait\";INT(TIMER-z+.5)"]
write("sound", s_)
