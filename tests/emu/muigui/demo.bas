REM $DIALECT MB5
GuiCreate
IF GuiApp = 0 THEN PRINT "MUI cannot make the windows." : END
FillList
GuiRun
GuiDispose
PRINT "bye"
END

SUB FillList
  MUIListInsert names, "Doris"
END SUB

SUB AddName
  IF LEN(MUIGetString(entry)) THEN MUIListInsert names, MUIGetString(entry)
  PRINT "add "; MUIGetString(entry); MUIListCount(names)
  MUISetStringContents entry, ""
END SUB

SUB ShowInfo
  PRINT "info "; MUIListEntry(names, MUIListActive(names)); MUIMenuGetChecked(loud)
  MUISetText infotext, "Chosen: " + MUIListEntry(names, MUIListActive(names))
  MUIWindowOpen info
END SUB

REM ==== GUI begin - made from demo.mbgui, changes in this part get lost
GLOBAL ADDRESS main, GuiO3, GuiO4, loud, quit, names
GLOBAL ADDRESS GuiO9, GuiO10, entry, GuiO12, add, show
GLOBAL ADDRESS info, infotext, GuiO17
GLOBAL ADDRESS GuiApp
GLOBAL LONGINT GuiEnd

REM Makes all windows and opens the first one; without MUI GuiApp is 0
SUB GuiCreate
  muiFailed = 0
  MUIBegin
  MUITag MUIA_Application_Title, MUIKeep("Demo")
  MUITag MUIA_Application_Version, MUIKeep("$VER: " + "Demo" + " " + "1.0")
  MUITag MUIA_Application_Base, MUIKeep("DEMO")
  MUIBegin
  MUITag MUIA_Window_Title, MUIKeep("Names")
  MUITag MUIA_Window_ID, &H4D41494E
  MUIBegin
  MUIBegin
  MUITag MUIA_Menu_Title, MUIKeep("Project")
  MUIBegin
  MUITag MUIA_Menuitem_Title, MUIKeep("Loud")
  MUITag MUIA_Menuitem_Checkit, 1
  MUITag MUIA_Menuitem_Toggle, 1
  MUITag MUIA_Menuitem_Checked, 0
  loud = MUIEnd("Menuitem.mui")
  MUITag MUIA_Family_Child, loud
  MUITag MUIA_Family_Child, MUIBarItem
  MUIBegin
  MUITag MUIA_Menuitem_Title, MUIKeep("Quit")
  MUITag MUIA_Menuitem_Shortcut, MUIKeep("Q")
  quit = MUIEnd("Menuitem.mui")
  MUITag MUIA_Family_Child, quit
  GuiO4 = MUIEnd("Menu.mui")
  MUITag MUIA_Family_Child, GuiO4
  GuiO3 = MUIEnd("Menustrip.mui")
  MUITag MUIA_Window_Menustrip, GuiO3
  MUIBegin
  MUIBegin
  MUITag MUIA_Frame, 6
  MUITag MUIA_List_ConstructHook, -1
  MUITag MUIA_List_DestructHook, -1
  names = MUIEnd("List.mui")
  MUIListInsert names, "Anna"
  MUIListInsert names, "Bert"
  MUIListInsert names, "Carla"
  MUIBegin
  MUITag MUIA_Listview_List, names
  MUITag MUIA_CycleChain, 1
  MUIChild MUIEnd("Listview.mui")
  MUIBegin
  MUITag MUIA_Group_Horiz, 1
  GuiO10 = MUILabel("Name")
  MUIChild GuiO10
  MUIBegin
  MUITag MUIA_Frame, 4
  MUITag MUIA_CycleChain, 1
  MUITag MUIA_String_MaxLen, 81
  entry = MUIEnd("String.mui")
  MUIChild entry
  GuiO9 = MUIEnd("Group.mui")
  MUIChild GuiO9
  MUIBegin
  MUITag MUIA_Group_Horiz, 1
  MUITag MUIA_Group_SameSize, 1
  MUIBegin
  MUITag MUIA_Frame, 1
  MUITag MUIA_Font, -7
  MUITag MUIA_Background, 2
  MUITag MUIA_InputMode, 1
  MUITag MUIA_CycleChain, 1
  MUITag MUIA_Text_Contents, MUIKeep("Add")
  MUITag MUIA_Text_PreParse, MUIKeep(CHR$(27) + "c")
  MUITag MUIA_Text_HiChar, 65
  MUITag MUIA_ControlChar, 97
  add = MUIEnd("Text.mui")
  MUIChild add
  MUIBegin
  MUITag MUIA_Frame, 1
  MUITag MUIA_Font, -7
  MUITag MUIA_Background, 2
  MUITag MUIA_InputMode, 1
  MUITag MUIA_CycleChain, 1
  MUITag MUIA_Text_Contents, MUIKeep("Info")
  MUITag MUIA_Text_PreParse, MUIKeep(CHR$(27) + "c")
  MUITag MUIA_Text_HiChar, 73
  MUITag MUIA_ControlChar, 105
  show = MUIEnd("Text.mui")
  MUIChild show
  GuiO12 = MUIEnd("Group.mui")
  MUIChild GuiO12
  MUITag MUIA_Window_RootObject, MUIEnd("Group.mui")
  main = MUIEnd("Window.mui")
  MUITag MUIA_Application_Window, main
  MUIBegin
  MUITag MUIA_Window_Title, MUIKeep("Info")
  MUITag MUIA_Window_ID, &H494E464F
  MUIBegin
  MUIBegin
  MUITag MUIA_Frame, 3
  MUITag MUIA_Background, 4
  MUITag MUIA_Text_Contents, MUIKeep("nothing")
  MUITag MUIA_Text_PreParse, MUIKeep(CHR$(27) + "l")
  infotext = MUIEnd("Text.mui")
  MUIChild infotext
  MUIBegin
  MUITag MUIA_Frame, 1
  MUITag MUIA_Font, -7
  MUITag MUIA_Background, 2
  MUITag MUIA_InputMode, 1
  MUITag MUIA_CycleChain, 1
  MUITag MUIA_Text_Contents, MUIKeep("Close")
  MUITag MUIA_Text_PreParse, MUIKeep(CHR$(27) + "c")
  MUITag MUIA_Text_HiChar, 67
  MUITag MUIA_ControlChar, 99
  GuiO17 = MUIEnd("Text.mui")
  MUIChild GuiO17
  MUITag MUIA_Window_RootObject, MUIEnd("Group.mui")
  info = MUIEnd("Window.mui")
  MUITag MUIA_Application_Window, info
  GuiApp = MUIEnd("Application.mui")
  IF GuiApp = 0 THEN EXIT SUB
  MUINotify main, MUIA_Window_CloseRequest, 1, GuiApp, 1
  MUINotify quit, MUIA_Menuitem_Trigger, MUIV_EveryTime, GuiApp, 2
  MUINotify names, MUIA_List_DoubleClick, 1, GuiApp, 3
  MUINotify entry, MUIA_String_Acknowledge, MUIV_EveryTime, GuiApp, 4
  MUINotify add, MUIA_Pressed, 0, GuiApp, 5
  MUINotify show, MUIA_Pressed, 0, GuiApp, 6
  MUINotify info, MUIA_Window_CloseRequest, 1, GuiApp, 7
  MUINotify GuiO17, MUIA_Pressed, 0, GuiApp, 8
  MUIWindowOpen main
END SUB

REM Waits and calls your SUBs, until GuiQuit or the end of the first window
SUB GuiRun
  GuiEnd = 0
  WHILE GuiEnd = 0
    SELECT CASE MUIWaitEvent(GuiApp)
    CASE MUIV_Application_ReturnID_Quit
      GuiEnd = 1
    CASE 1
      GuiEnd = 1
    CASE 2
      GuiEnd = 1
    CASE 3
      CALL ShowInfo
    CASE 4
      CALL AddName
    CASE 5
      CALL AddName
    CASE 6
      CALL ShowInfo
    CASE 7
      MUIWindowClose info
    CASE 8
      MUIWindowClose info
    END SELECT
  WEND
END SUB

SUB GuiQuit
  GuiEnd = 1
END SUB

SUB GuiDispose
  MUIDispose GuiApp
  GuiApp = 0
END SUB

REM What a program for MUI needs. The GUI builder puts this part into the program.
REM Most names are those of the MUI module of ACE; the code is from MUIBasic5.
CONST MUIA_Application_Author = &H80424842, MUIA_Application_Base = &H8042E07A
CONST MUIA_Application_Copyright = &H8042EF4D, MUIA_Application_Description = &H80421FC6
CONST MUIA_Application_Title = &H804281B8, MUIA_Application_Version = &H8042B33F
CONST MUIA_Application_Window = &H8042BFE0, MUIA_Application_Sleep = &H80425711
CONST MUIA_Window_CloseRequest = &H8042E86E, MUIA_Window_ID = &H804201BD
CONST MUIA_Window_Menustrip = &H8042855E, MUIA_Window_Open = &H80428AA0
CONST MUIA_Window_RootObject = &H8042CBA5, MUIA_Window_Title = &H8042AD3D
CONST MUIA_ControlChar = &H8042120B, MUIA_CycleChain = &H80421CE7
CONST MUIA_Disabled = &H80423661, MUIA_FixHeight = &H8042A92B, MUIA_FixWidth = &H8042A3F1
CONST MUIA_Frame = &H8042AC64, MUIA_FrameTitle = &H8042D1C7, MUIA_Background = &H8042545B
CONST MUIA_InputMode = &H8042FB04, MUIA_Pressed = &H80423535, MUIA_Selected = &H8042654B
CONST MUIA_ShortHelp = &H80428FE3, MUIA_ShowMe = &H80429BA8, MUIA_ShowSelState = &H8042CAAC
CONST MUIA_Weight = &H80421D1F, MUIA_Font = &H8042BE50, MUIA_FixHeightTxt = &H804276F2, MUIA_ObjectID = &H8042D76E
CONST MUIA_Group_ActivePage = &H80424199, MUIA_Group_Child = &H804226E6
CONST MUIA_Group_Columns = &H8042F416, MUIA_Group_Horiz = &H8042536B
CONST MUIA_Group_SameSize = &H80420860, MUIA_Group_Spacing = &H8042866D
CONST MUIA_Register_Titles = &H804297EC, MUIA_Register_Frame = &H8042349B
CONST MUIA_Rectangle_HBar = &H8042C943, MUIA_Rectangle_VBar = &H80422204
CONST MUIA_Text_HiChar = &H804218FF, MUIA_List_DoubleClick = &H80424635
CONST MUIA_Text_Contents = &H8042F8DC, MUIA_Text_PreParse = &H8042566D
CONST MUIA_Image_Spec = &H804233D5, MUIA_Image_FreeVert = &H8042EA28
CONST MUIA_String_Accept = &H8042E3E1, MUIA_String_Acknowledge = &H8042026C
CONST MUIA_String_Contents = &H80428FFD, MUIA_String_Integer = &H80426E8A
CONST MUIA_String_MaxLen = &H80424984, MUIA_String_Secret = &H80428769
CONST MUIA_Cycle_Active = &H80421788, MUIA_Cycle_Entries = &H80420629
CONST MUIA_Radio_Active = &H80429B41, MUIA_Radio_Entries = &H8042B6A1
CONST MUIA_Numeric_Max = &H8042D78A, MUIA_Numeric_Min = &H8042E404, MUIA_Numeric_Value = &H8042AE3A
CONST MUIA_Gauge_Current = &H8042F0DD, MUIA_Gauge_Horiz = &H804232DD, MUIA_Gauge_Max = &H8042BCDB
CONST MUIA_List_Active = &H8042391C, MUIA_List_Entries = &H80421654
CONST MUIA_List_ConstructHook = &H8042894F, MUIA_List_DestructHook = &H804297CE
CONST MUIA_Listview_List = &H8042BCCE, MUIA_Listview_DoubleClick = &H80424635
CONST MUIA_Family_Child = &H8042C696, MUIA_Menu_Title = &H8042A0E3
CONST MUIA_Menuitem_Checked = &H8042562A, MUIA_Menuitem_Checkit = &H80425ACE
CONST MUIA_Menuitem_Enabled = &H8042AE0F, MUIA_Menuitem_Shortcut = &H80422030
CONST MUIA_Menuitem_Title = &H804218BE, MUIA_Menuitem_Toggle = &H80424D5C
CONST MUIA_Menuitem_Trigger = &H80426F32
CONST MUIM_Notify = &H8042C9CB, MUIM_Application_NewInput = &H80423BA6
CONST MUIM_Application_ReturnID = &H804276EF, MUIV_Application_ReturnID_Quit = -1
CONST MUIM_List_Clear = &H8042AD89, MUIM_List_GetEntry = &H804280EC
CONST MUIM_List_InsertSingle = &H804254D5, MUIM_List_Remove = &H8042647E
CONST MUIV_EveryTime = &H49893131, MUIV_List_Insert_Bottom = -3

DECLARE FUNCTION ADDRESS MUI_NewObjectA(ADDRESS kind, ADDRESS tags) LIBRARY
DECLARE FUNCTION ADDRESS MUI_MakeObjectA(LONGINT kind, ADDRESS params) LIBRARY
DECLARE FUNCTION LONGINT CallHookPkt(ADDRESS hook, ADDRESS object, ADDRESS packet) LIBRARY
DECLARE FUNCTION LONGINT _GetAttr(LONGINT attribute, ADDRESS object, ADDRESS place) LIBRARY
DECLARE FUNCTION LONGINT _Wait(LONGINT signals) LIBRARY

GLOBAL ADDRESS muiTags, muiWork
GLOBAL LONGINT muiFailed

REM A list of tags: the one around it, the bytes in use, then the tags (at most 250)
SUB MUIBegin
  ADDRESS l
  l = ALLOC(2016, 7)
  IF l = 0 THEN ERROR 7
  POKEL l, muiTags
  muiTags = l
END SUB

SUB MUITag(LONGINT tag, LONGINT v)
  LONGINT n
  n = PEEKL(muiTags + 4)
  IF n >= 2000 THEN ERROR 7
  POKEL muiTags + 8 + n, tag
  POKEL muiTags + 12 + n, v
  POKEL muiTags + 4, n + 8
END SUB

REM The object with the tags since MUIBegin
SUB ADDRESS MUIEnd(STRING kind)
  ADDRESS l
  l = muiTags
  MUIEnd = MUI_NewObjectA(SADD(kind), l + 8)
  muiTags = PEEKL(l)
  FREE l
END SUB

REM MUI does not copy every text, so these stay until the end of the program
SUB ADDRESS MUIKeep(STRING t)
  ADDRESS p
  p = ALLOC(LEN(t) + 1, 7)
  IF p = 0 THEN ERROR 7
  IF LEN(t) THEN CopyMem SADD(t), p, LEN(t)
  MUIKeep = p
END SUB

REM "one|two|three" as a list of texts, ends with 0
SUB ADDRESS MUIEntries(STRING t)
  ADDRESS p
  LONGINT n, i, a
  n = 1
  FOR i = 1 TO LEN(t)
    IF MID$(t, i, 1) = "|" THEN n = n + 1
  NEXT
  p = ALLOC(n * 4 + 4, 7)
  IF p = 0 THEN ERROR 7
  MUIEntries = p
  a = 1
  DO
    i = INSTR(a, t, "|")
    IF i = 0 THEN i = LEN(t) + 1
    POKEL p, MUIKeep(MID$(t, a, i - a))
    p = p + 4
    a = i + 1
  LOOP UNTIL a > LEN(t) + 1
END SUB

SUB MUIChild(ADDRESS child)
  IF child THEN
    MUITag MUIA_Group_Child, child
  ELSE
    muiFailed = muiFailed + 1
  END IF
END SUB

REM Calls a method: fill muiWork from 0 on, MUIM_... first
SUB ADDRESS MUIBuffer
  IF muiWork = 0 THEN muiWork = ALLOC(80, 7)
  MUIBuffer = muiWork
END SUB

SUB LONGINT DoMethodA(ADDRESS object, ADDRESS packet)
  IF object THEN DoMethodA = CallHookPkt(PEEKL(object - 4), object, packet)
END SUB

SUB LONGINT MUIMethod(ADDRESS object, LONGINT what, LONGINT a, LONGINT b)
  ADDRESS m
  m = MUIBuffer
  POKEL m, what
  POKEL m + 4, a
  POKEL m + 8, b
  MUIMethod = DoMethodA(object, m)
END SUB

REM event comes out of MUIWaitEvent when attribute gets this value
SUB MUINotify(ADDRESS object, LONGINT attribute, LONGINT v, ADDRESS app, LONGINT event)
  ADDRESS m
  LONGINT r
  m = MUIBuffer
  POKEL m, MUIM_Notify
  POKEL m + 4, attribute
  POKEL m + 8, v
  POKEL m + 12, app
  POKEL m + 16, 2
  POKEL m + 20, MUIM_Application_ReturnID
  POKEL m + 24, event
  r = DoMethodA(object, m)
END SUB

REM The next event; -1 is the end of the program, also by Ctrl-C
SUB LONGINT MUIWaitEvent(ADDRESS app)
  LONGINT event, s
  ADDRESS place
  place = MUIBuffer + 72
  DO
    event = MUIMethod(app, MUIM_Application_NewInput, place, 0)
    s = PEEKL(place)
    IF event = 0 AND s <> 0 THEN
      s = _Wait(s OR &H1000)
      POKEL place, s
      IF s AND &H1000 THEN event = MUIV_Application_ReturnID_Quit
    END IF
  LOOP UNTIL event
  MUIWaitEvent = event
END SUB

SUB ADDRESS MUIBarItem
  MUIBegin
  MUITag MUIA_Menuitem_Title, -1
  MUIBarItem = MUIEnd("Menuitem.mui")
END SUB

SUB MUIDispose(ADDRESS object)
  IF object THEN MUI_DisposeObject object
END SUB

SUB MUISet(ADDRESS object, LONGINT attribute, LONGINT v)
  ADDRESS t
  t = MUIBuffer + 32
  POKEL t, attribute
  POKEL t + 4, v
  POKEL t + 8, 0
  IF object THEN SetAttrsA object, t
END SUB

SUB MUISetStr(ADDRESS object, LONGINT attribute, STRING t)
  MUISet object, attribute, MUIKeep(t)
END SUB

SUB LONGINT MUIGet(ADDRESS object, LONGINT attribute)
  ADDRESS place
  LONGINT r
  place = MUIBuffer + 76
  POKEL place, 0
  IF object THEN r = _GetAttr(attribute, object, place)
  MUIGet = PEEKL(place)
END SUB

REM In the height of something with a frame, as next to a field to type in
SUB ADDRESS MUILabel(STRING t)
  POKEL MUIBuffer, MUIKeep(t)
  POKEL muiWork + 4, 512
  MUILabel = MUI_MakeObjectA(1, muiWork)
END SUB

REM For the program itself
SUB MUISetText(ADDRESS object, STRING t)
  MUISet object, MUIA_Text_Contents, SADD(t)
END SUB

SUB MUISetStringContents(ADDRESS object, STRING t)
  MUISet object, MUIA_String_Contents, SADD(t)
END SUB

SUB STRING MUIGetString(ADDRESS object)
  LONGINT p
  p = MUIGet(object, MUIA_String_Contents)
  IF p THEN MUIGetString = CSTR(p)
END SUB

SUB LONGINT MUIGetInteger(ADDRESS object)
  MUIGetInteger = MUIGet(object, MUIA_String_Integer)
END SUB

SUB MUISetValue(ADDRESS object, LONGINT v)
  MUISet object, MUIA_Numeric_Value, v
END SUB

SUB LONGINT MUIGetValue(ADDRESS object)
  MUIGetValue = MUIGet(object, MUIA_Numeric_Value)
END SUB

SUB MUISetGauge(ADDRESS object, LONGINT v)
  MUISet object, MUIA_Gauge_Current, v
END SUB

SUB MUISetChecked(ADDRESS object, LONGINT v)
  MUISet object, MUIA_Selected, v
END SUB

SUB LONGINT MUIGetChecked(ADDRESS object)
  MUIGetChecked = MUIGet(object, MUIA_Selected)
END SUB

SUB MUISetDisabled(ADDRESS object, LONGINT v)
  MUISet object, MUIA_Disabled, v
END SUB

SUB MUIWindowOpen(ADDRESS w)
  MUISet w, MUIA_Window_Open, 1
END SUB

SUB MUIWindowClose(ADDRESS w)
  MUISet w, MUIA_Window_Open, 0
END SUB

SUB LONGINT MUIWindowIsOpen(ADDRESS w)
  MUIWindowIsOpen = MUIGet(w, MUIA_Window_Open)
END SUB

SUB MUIWindowTitle(ADDRESS w, STRING t)
  MUISetStr w, MUIA_Window_Title, t
END SUB

SUB MUIListInsert(ADDRESS l, STRING t)
  LONGINT r
  r = MUIMethod(l, MUIM_List_InsertSingle, SADD(t), MUIV_List_Insert_Bottom)
END SUB

SUB MUIListRemove(ADDRESS l, LONGINT position)
  LONGINT r
  r = MUIMethod(l, MUIM_List_Remove, position, 0)
END SUB

SUB MUIListClear(ADDRESS l)
  LONGINT r
  r = MUIMethod(l, MUIM_List_Clear, 0, 0)
END SUB

SUB LONGINT MUIListCount(ADDRESS l)
  MUIListCount = MUIGet(l, MUIA_List_Entries)
END SUB

REM from 0 on, -1 is none
SUB LONGINT MUIListActive(ADDRESS l)
  MUIListActive = MUIGet(l, MUIA_List_Active)
END SUB

SUB MUIListSetActive(ADDRESS l, LONGINT position)
  MUISet l, MUIA_List_Active, position
END SUB

SUB STRING MUIListEntry(ADDRESS l, LONGINT position)
  LONGINT r
  ADDRESS place
  place = MUIBuffer + 64
  POKEL place, 0
  IF position >= 0 THEN r = MUIMethod(l, MUIM_List_GetEntry, position, place)
  IF PEEKL(place) THEN MUIListEntry = CSTR(PEEKL(place))
END SUB

SUB LONGINT MUIMenuGetChecked(ADDRESS item)
  MUIMenuGetChecked = MUIGet(item, MUIA_Menuitem_Checked)
END SUB

SUB MUIMenuSetChecked(ADDRESS item, LONGINT v)
  MUISet item, MUIA_Menuitem_Checked, v
END SUB

SUB MUIMenuEnable(ADDRESS item, LONGINT v)
  MUISet item, MUIA_Menuitem_Enabled, v
END SUB
REM ==== GUI end
