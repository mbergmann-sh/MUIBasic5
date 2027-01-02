#!/usr/bin/env python3
"""Programs made by the GUI builder: mb5 --gui.    python3 tests/core/gui.py build/mb5.host"""
import os, re, subprocess, sys, tempfile
tool = os.path.abspath(sys.argv[1])
here = os.path.dirname(os.path.abspath(__file__))
good = wrong = 0


def test(what, right):
    global good, wrong
    if right:
        good += 1
    else:
        wrong += 1
        print('wrong:', what)


def run(*words):
    r = subprocess.run([tool] + list(words), capture_output=True, text=True, timeout=60,
                       encoding='latin-1')
    return r.returncode, r.stdout + r.stderr


def text(path):
    with open(path, encoding='latin-1', newline='') as f:
        return f.read()


def save(path, t):
    with open(path, 'w', encoding='latin-1', newline='') as f:
        f.write(t)


EVERY = '''MBGUI 1
APPLICATION
 Title = "All ""kinds"""
 Author = "\xe4"
 WINDOW w
  Direction = horizontal
  MENUS
   MENU
    Title = "M"
    ITEM it
     Title = "I"
     Key = "I"
     Checkable = 1
     Checked = 1
     Disabled = 1
     OnChoose = "*OPEN second"
    END
    SEPARATOR
    END
   END
  END
  REGISTER
   Titles = "One|Two"
   GROUP
    Columns = 2
    Title = "T"
    LABEL
     Text = "L"
    END
    STRING s
     Text = "x"
     Accept = "xyz"
     Secret = 1
     OnEnter = Entered
    END
    CHECK c
     Checked = 1
     OnChange = Changed
    END
    CYCLE cy
     Entries = "a|b||c"
     Active = 1
     OnChange = Changed
    END
   END
   GROUP
    Spacing = 0
    SameSize = 1
    RADIO
    END
    SLIDER sl
     Min = -5
     Max = 5
     Value = -2
     OnChange = Slid
    END
    GAUGE
    END
   END
  END
  LINE
   Direction = vertical
  END
  GROUP
   LINE
   END
   TEXT t
    Align = center
    Help = "help"
    Weight = 50
   END
   LIST l
    Entries = "one|two"
    OnSelect = Chosen
    OnDoubleClick = Twice
   END
   SPACE
    Height = 10
    Width = 10
   END
   BUTTON
    Text = "_Close"
    OnClick = "*CLOSE"
    Disabled = 1
   END
  END
 END
 WINDOW second
  Open = 1
  OnClose = Closing
 END
END
'''
with tempfile.TemporaryDirectory() as d:
    source, program = os.path.join(d, 'every.mbgui'), os.path.join(d, 'every.bas')
    save(source, EVERY)
    code, out = run('--gui', source, program)
    test('new program: ' + out, code == 0 and not out)
    t = text(program)
    code, out = run('--check', program)
    test('every kind of object: ' + out, code == 0)
    # a name without GLOBAL is a SINGLE and rounds the address
    known = {w.strip() for l in t.split('\n') if l.startswith('GLOBAL ADDRESS ')
             for w in l[15:].split(',')}
    made = set(re.findall(r'^\s+(\w+) = MUIEnd\(', t, re.M)) | set(
        re.findall(r'^\s+(GuiO\d+) = ', t, re.M))
    test('objects without GLOBAL: %s' % sorted(made - known - {'MUIBarItem', 'MUILabel'}),
         not made - known - {'MUIBarItem', 'MUILabel'})
    for s in 'Entered', 'Changed', 'Slid', 'Chosen', 'Twice', 'Closing':
        test('one SUB ' + s, t.count('SUB %s\n' % s) == 1 and 'CALL %s\n' % s in t)
    test('quotes', '"All " + CHR$(34) + "kinds" + CHR$(34)' in t)
    run('--gui', source, program)
    test('title', 'MUIA_Application_Title, MUIKeep("All ' in t)
    test('made again it is the same', text(program) == t)
    # own code around the part stays, and only what is new comes in front of it
    mine = t.replace('SUB Slid\n  REM', '\tsub  slid static\n  PRINT "mine"\n  REM').replace(
        'REM Fill lists and so on here', 'PRINT "start"') + "' behind\n"
    save(program, mine)
    run('--gui', source, program)
    test('own code stays', text(program) == mine)
    save(source, EVERY.replace('OnChange = Slid', 'OnChange = Fresh'))
    run('--gui', source, program)
    now = text(program)
    begin = mine.index('REM ==== GUI begin')
    test('only the new SUB is added', now.startswith(mine[:begin] + 'SUB Fresh\n') and
         now.endswith("REM ==== GUI end\n' behind\n") and now.count('SUB Fresh') == 1)
    code, out = run('--check', program)
    test('and it is still a program: ' + out, code == 0)
    save(program, 'PRINT 1')
    run('--gui', source, program)
    test('into a program without the part', text(program).startswith('PRINT 1\nSUB ') and
         'REM ==== GUI end' in text(program))
    save(program, 'PRINT 1\n')
    save(source, EVERY.replace('second', 'screen'))
    code, out = run('--gui', source, program)
    test('a word of BASIC: ' + out, code == 10 and 'word of BASIC' in out and
         text(program) == 'PRINT 1\n')
    save(source, EVERY.replace(' Title = "All ""kinds"""\n', ''))
    run('--gui', source, program)
    test('without a title it is the name of the file',
         'MUIA_Application_Title, MUIKeep("every")' in text(program))
    sample = os.path.join(here, '../emu/muigui/demo')
    save(program, text(sample + '.bas'))
    code, out = run('--gui', sample + '.mbgui', program)
    test('the sample is up to date', code == 0 and text(program) == text(sample + '.bas'))
print('gui: %d good, %d wrong' % (good, wrong))
sys.exit(wrong != 0)
