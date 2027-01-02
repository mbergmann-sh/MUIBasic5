
/****************************************************************

   This file was created automatically by `FlexCat 2.18'
   from "ide/locale/MUIBasic5.cd"

   using CatComp.sd 1.2 (24.09.1999)

   Do NOT edit by hand!

****************************************************************/

#ifndef MUIBasic5_STRINGS_H
#define MUIBasic5_STRINGS_H

#ifndef EXEC_TYPES_H
#include <exec/types.h>
#endif

#ifdef  MUIBasic5_BASIC_CODE
#undef  MUIBasic5_BASIC
#undef  MUIBasic5_CODE
#define MUIBasic5_BASIC
#define MUIBasic5_CODE
#endif

#ifdef  MUIBasic5_BASIC
#undef  MUIBasic5_ARRAY
#undef  MUIBasic5_BLOCK
#define MUIBasic5_ARRAY
#define MUIBasic5_BLOCK
#endif

#ifdef  MUIBasic5_ARRAY
#undef  MUIBasic5_NUMBERS
#undef  MUIBasic5_STRINGS
#define MUIBasic5_NUMBERS
#define MUIBasic5_STRINGS
#endif

#ifdef  MUIBasic5_BLOCK
#undef  MUIBasic5_STRINGS
#define MUIBasic5_STRINGS
#endif


#ifdef MUIBasic5_CODE
#include <proto/locale.h>
extern struct Library *LocaleBase;
#endif

#ifdef MUIBasic5_NUMBERS

#define MSG_MENU_PROJECT 0
#define MSG_MENU_NEW 1
#define MSG_MENU_NEW3 2
#define MSG_MENU_NEW2 3
#define MSG_MENU_OPEN 4
#define MSG_MENU_SAVE 5
#define MSG_MENU_SAVEAS 6
#define MSG_MENU_QUIT 7
#define MSG_MENU_EDIT 8
#define MSG_MENU_UNDO 9
#define MSG_MENU_REDO 10
#define MSG_MENU_CUT 11
#define MSG_MENU_COPY 12
#define MSG_MENU_PASTE 13
#define MSG_MENU_FIND 14
#define MSG_MENU_FINDNEXT 15
#define MSG_MENU_REPLACE 16
#define MSG_MENU_BUILD 17
#define MSG_MENU_RUN 18
#define MSG_MENU_COMPILE 19
#define MSG_MENU_FPU 20
#define MSG_MENU_DEBUG 21
#define MSG_MENU_STOP 22
#define MSG_MENU_DIRECT 23
#define MSG_MENU_TOOLS 24
#define MSG_MENU_FDCONVERT 25
#define MSG_MENU_MUIGUI 26
#define MSG_MENU_REACTION 27
#define MSG_MENU_GADTOOLS 28
#define MSG_MENU_PREFS 29
#define MSG_MENU_PREFERENCES 30
#define MSG_MENU_PREFS_SAVE 31
#define MSG_MENU_PREFS_SAVEAS 32
#define MSG_MENU_PREFS_LOAD 33
#define MSG_MENU_PREFS_MUI 34
#define MSG_MENU_HELP 35
#define MSG_MENU_MANUAL 36
#define MSG_MENU_COMMANDS 37
#define MSG_MENU_ABOUT 38
#define MSG_MENU_ABOUTMUI 39
#define MSG_HELP_NEW 40
#define MSG_HELP_OPEN 41
#define MSG_HELP_SAVE 42
#define MSG_HELP_UNDO 43
#define MSG_HELP_REDO 44
#define MSG_HELP_CUT 45
#define MSG_HELP_COPY 46
#define MSG_HELP_PASTE 47
#define MSG_HELP_FIND 48
#define MSG_HELP_BUILD 49
#define MSG_HELP_RUN 50
#define MSG_HELP_COMMANDS 51
#define MSG_UNTITLED 52
#define MSG_LIST_FILE 53
#define MSG_LIST_LINE 54
#define MSG_LIST_MESSAGE 55
#define MSG_LIST_HELP 56
#define MSG_STATUS_READY 57
#define MSG_STATUS_POSITION 58
#define MSG_STATUS_LOADED 59
#define MSG_STATUS_DETOKENISED 60
#define MSG_STATUS_SAVED 61
#define MSG_STATUS_COMPILING 62
#define MSG_STATUS_CONVERTING 63
#define MSG_STATUS_COMPILED 64
#define MSG_STATUS_COMPILED_MESSAGES 65
#define MSG_STATUS_STARTED 66
#define MSG_STATUS_FAILED 67
#define MSG_STATUS_CONVERTED 68
#define MSG_STATUS_BUSY 69
#define MSG_STATUS_NOTFOUND 70
#define MSG_STATUS_REPLACED 71
#define MSG_STATUS_PREFS_SAVED 72
#define MSG_ASL_OPEN 73
#define MSG_ASL_SAVE 74
#define MSG_ASL_FD 75
#define MSG_ASL_PREFS_LOAD 76
#define MSG_ASL_PREFS_SAVE 77
#define MSG_REQ_OK 78
#define MSG_REQ_UNSAVED 79
#define MSG_REQ_UNSAVED_GADS 80
#define MSG_REQ_QUIT 81
#define MSG_REQ_QUIT_GADS 82
#define MSG_REQ_QUIT_UNSAVED 83
#define MSG_REQ_QUIT_UNSAVED_GADS 84
#define MSG_REQ_OVERWRITE 85
#define MSG_REQ_OVERWRITE_GADS 86
#define MSG_REQ_SAVEFIRST 87
#define MSG_REQ_NOPROGRAM 88
#define MSG_REQ_NO68000FPU 89
#define MSG_REQ_NOMANUAL 90
#define MSG_REQ_NOCOMMANDS 91
#define MSG_REQ_ABOUT 92
#define MSG_ERR_READ 93
#define MSG_ERR_WRITE 94
#define MSG_ERR_DAMAGED 95
#define MSG_ERR_MEMORY 96
#define MSG_ERR_START 97
#define MSG_FIND_TITLE 98
#define MSG_FIND_TEXT 99
#define MSG_FIND_REPLACE 100
#define MSG_FIND_CASE 101
#define MSG_FIND_NEXT 102
#define MSG_FIND_REPLACE_ONE 103
#define MSG_FIND_REPLACE_ALL 104
#define MSG_PREFS_TITLE 105
#define MSG_PREFS_AUTHOR 106
#define MSG_PREFS_NAME 107
#define MSG_PREFS_COMPANY 108
#define MSG_PREFS_EMAIL 109
#define MSG_PREFS_COMPILER 110
#define MSG_PREFS_CPU 111
#define MSG_PREFS_FPU 112
#define MSG_PREFS_OPTIMISE 113
#define MSG_PREFS_OPT0 114
#define MSG_PREFS_OPT1 115
#define MSG_PREFS_OPT2 116
#define MSG_PREFS_DIALECT 117
#define MSG_PREFS_DIALECT_AUTO 118
#define MSG_PREFS_FILES 119
#define MSG_PREFS_PATH 120
#define MSG_PREFS_SAVE 121
#define MSG_PREFS_USE 122
#define MSG_PREFS_CANCEL 123
#define MSG_COMMANDS_TITLE 124
#define MSG_COMMANDS_FILTER 125
#define MSG_COMMANDS_HINT 126
#define MSG_COMMANDS_FILE 127
#define MSG_DEBUG_TITLE 128
#define MSG_DEBUG_IDLE 129
#define MSG_DEBUG_RUNNING 130
#define MSG_DEBUG_ENDED 131
#define MSG_DEBUG_AT 132
#define MSG_DEBUG_BREAKPOINT 133
#define MSG_DEBUG_PAUSED 134
#define MSG_DEBUG_STOP 135
#define MSG_DEBUG_ERROR 136
#define MSG_DEBUG_WINDOW 137
#define MSG_DEBUG_GO 138
#define MSG_DEBUG_STEP 139
#define MSG_DEBUG_OVER 140
#define MSG_DEBUG_OUT 141
#define MSG_DEBUG_PAUSE 142
#define MSG_DEBUG_END 143
#define MSG_DEBUG_FOLLOW 144
#define MSG_DEBUG_SUB 145
#define MSG_DEBUG_VARIABLE 146
#define MSG_DEBUG_VALUE 147
#define MSG_DEBUG_CALL 148
#define MSG_TEMPLATE_AUTHOR 149
#define MSG_TEMPLATE_DATE 150
#define MSG_TEMPLATE_TARGET 151
#define MSG_E_NONE 152
#define MSG_E_MEMORY 153
#define MSG_E_SYNTAX 154
#define MSG_E_EXPRESSION 155
#define MSG_E_EXPECTED 156
#define MSG_E_NO_END 157
#define MSG_E_NO_START 158
#define MSG_E_NESTING 159
#define MSG_E_TYPE 160
#define MSG_E_LABEL_UNKNOWN 161
#define MSG_E_LABEL_TWICE 162
#define MSG_E_NAME_UNKNOWN 163
#define MSG_E_NAME_TWICE 164
#define MSG_E_ARGUMENTS 165
#define MSG_E_NOT_CALLABLE 166
#define MSG_E_TYPE_UNKNOWN 167
#define MSG_E_NOT_A_CLASS 168
#define MSG_E_COMBINATION 169
#define MSG_MENU_QBASIC 170
#define MSG_ASL_QBASIC 171
#define MSG_STATUS_QBASIC 172
#define MSG_ERR_QBINARY 173
#define MSG_Q_RENAMED 174
#define MSG_Q_LEFT_OUT 175
#define MSG_Q_ZERO 176
#define MSG_Q_MISSING 177
#define MSG_Q_DELAY 178
#define MSG_Q_INCLUDE 179
#define MSG_PREFS_EDITOR 180
#define MSG_PREFS_KEYWORDS 181
#define MSG_PREFS_TEXTS 182
#define MSG_PREFS_NUMBERS 183
#define MSG_PREFS_COMMENTS 184
#define MSG_PREFS_HOVER 185
#define MSG_PREFS_FACTORY 186
#define MSG_NEW_TITLE 187
#define MSG_NEW_LANGUAGE 188
#define MSG_NEW_SYSTEM 189
#define MSG_NEW_OK 190
#define MSG_E_NO_NAME 191
#define MSG_E_NO_VARIABLE 192
#define MSG_E_NO_ARRAY 193
#define MSG_E_NO_LABEL 194
#define MSG_E_NO_LETTER 195
#define MSG_E_RECORDS 196
#define MSG_E_MACHINE 197
#define MSG_LINE_END 198
#define MSG_TEXT_EXPECTED 199
#define MSG_NUMBER_EXPECTED 200
#define MSG_INTEGER_EXPECTED 201
#define MSG_LONG_EXPECTED 202
#define MSG_SINGLE_EXPECTED 203
#define MSG_DOUBLE_EXPECTED 204
#define MSG_ZERO_OR_ONE 205
#define MSG_PREFS_CAPITALS 206
#define MSG_MENU_GOTO 207
#define MSG_GOTO_TITLE 208
#define MSG_GOTO_LINE 209
#define MSG_GOTO_OK 210
#define MSG_COMMANDS_OK 211
#define MSG_GUI_TITLE 212
#define MSG_GUI_NEW 213
#define MSG_GUI_OPEN 214
#define MSG_GUI_SAVE 215
#define MSG_GUI_SAVEAS 216
#define MSG_GUI_UNDO 217
#define MSG_GUI_PREVIEW 218
#define MSG_GUI_PROGRAM 219
#define MSG_GUI_INSERT 220
#define MSG_GUI_OBJECTS 221
#define MSG_GUI_PROPERTIES 222
#define MSG_GUI_UP 223
#define MSG_GUI_DOWN 224
#define MSG_GUI_TWICE 225
#define MSG_GUI_DELETE 226
#define MSG_GUI_NAME 227
#define MSG_GUI_UNTITLED 228
#define MSG_GUI_ENTRIES 229
#define MSG_GUI_ASL_OPEN 230
#define MSG_GUI_ASL_SAVE 231
#define MSG_GUI_HINT_EVENT 232
#define MSG_GUI_HINT_ENTRIES 233
#define MSG_GUI_READY 234
#define MSG_GUI_NO_PLACE 235
#define MSG_GUI_NO_PREVIEW 236
#define MSG_GUI_BAD_FILE 237
#define MSG_GUI_BAD 238
#define MSG_GUI_MADE 239
#define MSG_GUI_SAVED 240
#define MSG_GUIK_APPLICATION 241
#define MSG_GUIK_WINDOW 242
#define MSG_GUIK_GROUP 243
#define MSG_GUIK_REGISTER 244
#define MSG_GUIK_LABEL 245
#define MSG_GUIK_TEXT 246
#define MSG_GUIK_BUTTON 247
#define MSG_GUIK_STRING 248
#define MSG_GUIK_CHECK 249
#define MSG_GUIK_CYCLE 250
#define MSG_GUIK_RADIO 251
#define MSG_GUIK_SLIDER 252
#define MSG_GUIK_GAUGE 253
#define MSG_GUIK_LIST 254
#define MSG_GUIK_SPACE 255
#define MSG_GUIK_LINE 256
#define MSG_GUIK_MENUS 257
#define MSG_GUIK_MENU 258
#define MSG_GUIK_ITEM 259
#define MSG_GUIK_SEPARATOR 260
#define MSG_GUIP_TITLE 261
#define MSG_GUIP_VERSION 262
#define MSG_GUIP_AUTHOR 263
#define MSG_GUIP_COPYRIGHT 264
#define MSG_GUIP_DESCRIPTION 265
#define MSG_GUIP_BASE 266
#define MSG_GUIP_DIRECTION 267
#define MSG_GUIP_OPEN 268
#define MSG_GUIP_ONCLOSE 269
#define MSG_GUIP_ID 270
#define MSG_GUIP_COLUMNS 271
#define MSG_GUIP_FRAME 272
#define MSG_GUIP_SAMESIZE 273
#define MSG_GUIP_SPACING 274
#define MSG_GUIP_TITLES 275
#define MSG_GUIP_TEXT 276
#define MSG_GUIP_ALIGN 277
#define MSG_GUIP_ONCLICK 278
#define MSG_GUIP_MAXLEN 279
#define MSG_GUIP_ACCEPT 280
#define MSG_GUIP_SECRET 281
#define MSG_GUIP_ONENTER 282
#define MSG_GUIP_CHECKED 283
#define MSG_GUIP_ONCHANGE 284
#define MSG_GUIP_ENTRIES 285
#define MSG_GUIP_ACTIVE 286
#define MSG_GUIP_MIN 287
#define MSG_GUIP_MAX 288
#define MSG_GUIP_VALUE 289
#define MSG_GUIP_ONSELECT 290
#define MSG_GUIP_ONDOUBLECLICK 291
#define MSG_GUIP_KEY 292
#define MSG_GUIP_CHECKABLE 293
#define MSG_GUIP_DISABLED 294
#define MSG_GUIP_ONCHOOSE 295
#define MSG_GUIP_HELP 296
#define MSG_GUIP_WEIGHT 297
#define MSG_GUIP_WIDTH 298
#define MSG_GUIP_HEIGHT 299
#define MSG_GUIC_VERTICAL 300
#define MSG_GUIC_HORIZONTAL 301
#define MSG_GUIC_LEFT 302
#define MSG_GUIC_CENTER 303
#define MSG_GUIC_RIGHT 304
#define MSG_GUIW_NAME 305
#define MSG_GUIW_KEYWORD 306
#define MSG_GUIW_TWICE 307
#define MSG_GUIW_WINDOW 308
#define MSG_GUIW_EVENT 309
#define MSG_GUIW_NUMBER 310
#define MSG_GUIW_RESERVED 311
#define MSG_REQ_INTHEWAY 312
#define MSG_REQ_INTHEWAY_GADS 313
#define MSG_ASL_PROGRAM 314
#define MSG_GUI_WRAP 315
#define MSG_GUI_UNWRAP 316
#define MSG_GUI_WRAPPED 317
#define MSG_GUI_UNWRAPPED 318
#define MSG_GUI_NO_WRAP 319
#define MSG_GUI_NO_UNWRAP 320
#define MSG_GUI_NO_PAGE 321
#define MSG_GUI_NO_UP 322
#define MSG_GUI_NO_DOWN 323
#define MSG_GUI_NO_DROP 324
#define MSG_GUI_NO_WINDOW 325
#define MSG_GUI_ONLY_ONE 326
#define MSG_GUI_HINT_TREE 327
#define MSG_MANUAL_FILE 328

#endif /* MUIBasic5_NUMBERS */


/****************************************************************************/


#ifdef MUIBasic5_STRINGS

#define MSG_MENU_PROJECT_STR "Project"
#define MSG_MENU_NEW_STR "New"
#define MSG_MENU_NEW3_STR "Program for AmigaOS 3.x..."
#define MSG_MENU_NEW2_STR "Program for AmigaOS 2.x..."
#define MSG_MENU_OPEN_STR "Open..."
#define MSG_MENU_SAVE_STR "Save"
#define MSG_MENU_SAVEAS_STR "Save as..."
#define MSG_MENU_QUIT_STR "Quit"
#define MSG_MENU_EDIT_STR "Edit"
#define MSG_MENU_UNDO_STR "Undo"
#define MSG_MENU_REDO_STR "Redo"
#define MSG_MENU_CUT_STR "Cut"
#define MSG_MENU_COPY_STR "Copy"
#define MSG_MENU_PASTE_STR "Paste"
#define MSG_MENU_FIND_STR "Find..."
#define MSG_MENU_FINDNEXT_STR "Find next"
#define MSG_MENU_REPLACE_STR "Replace..."
#define MSG_MENU_BUILD_STR "Build"
#define MSG_MENU_RUN_STR "Run program"
#define MSG_MENU_COMPILE_STR "Compile (%s)"
#define MSG_MENU_FPU_STR "Use FPU"
#define MSG_MENU_DEBUG_STR "Run in debugger"
#define MSG_MENU_STOP_STR "Breakpoint on/off"
#define MSG_MENU_DIRECT_STR "Direct mode"
#define MSG_MENU_TOOLS_STR "Tools"
#define MSG_MENU_FDCONVERT_STR "FDConvert..."
#define MSG_MENU_MUIGUI_STR "MUI GUI builder"
#define MSG_MENU_REACTION_STR "ReAction GUI builder"
#define MSG_MENU_GADTOOLS_STR "GadTools GUI builder"
#define MSG_MENU_PREFS_STR "Prefs"
#define MSG_MENU_PREFERENCES_STR "Preferences..."
#define MSG_MENU_PREFS_SAVE_STR "Save prefs"
#define MSG_MENU_PREFS_SAVEAS_STR "Save prefs as..."
#define MSG_MENU_PREFS_LOAD_STR "Load prefs..."
#define MSG_MENU_PREFS_MUI_STR "MUI prefs..."
#define MSG_MENU_HELP_STR "Help"
#define MSG_MENU_MANUAL_STR "Manual..."
#define MSG_MENU_COMMANDS_STR "Commands..."
#define MSG_MENU_ABOUT_STR "About MUIBasic5..."
#define MSG_MENU_ABOUTMUI_STR "About MUI..."
#define MSG_HELP_NEW_STR "New program text"
#define MSG_HELP_OPEN_STR "Open a program text"
#define MSG_HELP_SAVE_STR "Save the program text"
#define MSG_HELP_UNDO_STR "Undo the last change"
#define MSG_HELP_REDO_STR "Redo the change"
#define MSG_HELP_CUT_STR "Cut out the marked text"
#define MSG_HELP_COPY_STR "Copy the marked text"
#define MSG_HELP_PASTE_STR "Insert from the clipboard"
#define MSG_HELP_FIND_STR "Find and replace"
#define MSG_HELP_BUILD_STR "Compile the program"
#define MSG_HELP_RUN_STR "Compile and run the program"
#define MSG_HELP_COMMANDS_STR "List of all commands"
#define MSG_UNTITLED_STR "untitled %ld"
#define MSG_LIST_FILE_STR "File"
#define MSG_LIST_LINE_STR "Line"
#define MSG_LIST_MESSAGE_STR "Message"
#define MSG_LIST_HELP_STR "A double click goes to the place in the text."
#define MSG_STATUS_READY_STR "Ready."
#define MSG_STATUS_POSITION_STR "Line %ld, column %ld"
#define MSG_STATUS_LOADED_STR "%s loaded."
#define MSG_STATUS_DETOKENISED_STR "%s loaded and turned into plain text."
#define MSG_STATUS_SAVED_STR "%s saved."
#define MSG_STATUS_COMPILING_STR "Compiling %s..."
#define MSG_STATUS_CONVERTING_STR "Converting %s..."
#define MSG_STATUS_COMPILED_STR "%s written."
#define MSG_STATUS_COMPILED_MESSAGES_STR "%s written, see the messages."
#define MSG_STATUS_STARTED_STR "%s started."
#define MSG_STATUS_FAILED_STR "Not compiled, see the messages."
#define MSG_STATUS_CONVERTED_STR "%ld files converted."
#define MSG_STATUS_BUSY_STR "The compiler is still working."
#define MSG_STATUS_NOTFOUND_STR "Not found: %s"
#define MSG_STATUS_REPLACED_STR "%ld times replaced."
#define MSG_STATUS_PREFS_SAVED_STR "Preferences saved."
#define MSG_ASL_OPEN_STR "Open program text"
#define MSG_ASL_SAVE_STR "Save program text as"
#define MSG_ASL_FD_STR "Choose FD files"
#define MSG_ASL_PREFS_LOAD_STR "Load preferences"
#define MSG_ASL_PREFS_SAVE_STR "Save preferences as"
#define MSG_REQ_OK_STR "*_OK"
#define MSG_REQ_UNSAVED_STR "\033b%s\033n has been changed.\nSave it?"
#define MSG_REQ_UNSAVED_GADS_STR "*_Save|_Do not save|_Cancel"
#define MSG_REQ_QUIT_STR "Quit MUIBasic5?"
#define MSG_REQ_QUIT_GADS_STR "*_Quit|_Cancel"
#define MSG_REQ_QUIT_UNSAVED_STR "These texts are not saved:\n\n%s\nQuit MUIBasic5?"
#define MSG_REQ_QUIT_UNSAVED_GADS_STR "*_Save all|_Quit without saving|_Cancel"
#define MSG_REQ_OVERWRITE_STR "\033b%s\033n exists already.\nReplace it?"
#define MSG_REQ_OVERWRITE_GADS_STR "*_Replace|_Cancel"
#define MSG_REQ_SAVEFIRST_STR "Save the text first. The program is written beside it."
#define MSG_REQ_NOPROGRAM_STR "%s is no program and is not replaced."
#define MSG_REQ_NO68000FPU_STR "There is no program for a 68000 with FPU. Choose another processor or switch the FPU off."
#define MSG_REQ_NOMANUAL_STR "The manual is missing in the drawer Help."
#define MSG_REQ_NOCOMMANDS_STR "%s is missing."
#define MSG_REQ_ABOUT_STR "\033c\033bMUIBasic5 %s\033n (%s)\n\nBASIC for AmigaOS, compatible with AmigaBASIC\n\nby Michael Bergmann\n\nThanks to David Benn and Manfred Bergmann for ACE BASIC,\nStefan Stuntz and the MUI team for MUI,\nand the authors of TextEditor.mcc.\n\nLicence: Apache 2.0"
#define MSG_ERR_READ_STR "Cannot read %s."
#define MSG_ERR_WRITE_STR "Cannot write %s."
#define MSG_ERR_DAMAGED_STR "%s is damaged (line %ld)."
#define MSG_ERR_MEMORY_STR "Not enough memory."
#define MSG_ERR_START_STR "Cannot start %s."
#define MSG_FIND_TITLE_STR "Find and replace"
#define MSG_FIND_TEXT_STR "_Find"
#define MSG_FIND_REPLACE_STR "Replace _with"
#define MSG_FIND_CASE_STR "_Upper and lower case count"
#define MSG_FIND_NEXT_STR "Find _next"
#define MSG_FIND_REPLACE_ONE_STR "_Replace"
#define MSG_FIND_REPLACE_ALL_STR "Replace _all"
#define MSG_PREFS_TITLE_STR "Preferences"
#define MSG_PREFS_AUTHOR_STR "Author of the programs"
#define MSG_PREFS_NAME_STR "_Name"
#define MSG_PREFS_COMPANY_STR "Comp_any"
#define MSG_PREFS_EMAIL_STR "_E-mail"
#define MSG_PREFS_COMPILER_STR "Compiler"
#define MSG_PREFS_CPU_STR "_Processor"
#define MSG_PREFS_FPU_STR "Use _FPU"
#define MSG_PREFS_OPTIMISE_STR "_Optimisation"
#define MSG_PREFS_OPT0_STR "none"
#define MSG_PREFS_OPT1_STR "normal"
#define MSG_PREFS_OPT2_STR "strong"
#define MSG_PREFS_DIALECT_STR "_Language"
#define MSG_PREFS_DIALECT_AUTO_STR "by file name (.b: ACE)"
#define MSG_PREFS_FILES_STR "Files"
#define MSG_PREFS_PATH_STR "P_rojects"
#define MSG_PREFS_SAVE_STR "_Save"
#define MSG_PREFS_USE_STR "_Use"
#define MSG_PREFS_CANCEL_STR "_Cancel"
#define MSG_COMMANDS_TITLE_STR "Commands"
#define MSG_COMMANDS_FILTER_STR "_Find"
#define MSG_COMMANDS_HINT_STR "A click shows the syntax and what the command does."
#define MSG_COMMANDS_FILE_STR "Help/commands.english"
#define MSG_DEBUG_TITLE_STR "Debugger"
#define MSG_DEBUG_IDLE_STR "No program is running."
#define MSG_DEBUG_RUNNING_STR "The program is running."
#define MSG_DEBUG_ENDED_STR "The program has ended."
#define MSG_DEBUG_AT_STR "Line %ld of %s%s"
#define MSG_DEBUG_BREAKPOINT_STR "Breakpoint in line %ld of %s%s"
#define MSG_DEBUG_PAUSED_STR "Paused in line %ld of %s%s"
#define MSG_DEBUG_STOP_STR "STOP in line %ld of %s%s"
#define MSG_DEBUG_ERROR_STR "Error in line %ld of %s: %s"
#define MSG_DEBUG_WINDOW_STR "The last program has not ended yet. Close its window first."
#define MSG_DEBUG_GO_STR "_Run"
#define MSG_DEBUG_STEP_STR "_Step"
#define MSG_DEBUG_OVER_STR "Step _over"
#define MSG_DEBUG_OUT_STR "Step o_ut"
#define MSG_DEBUG_PAUSE_STR "_Pause"
#define MSG_DEBUG_END_STR "_End"
#define MSG_DEBUG_FOLLOW_STR "Follow every line"
#define MSG_DEBUG_SUB_STR "SUB"
#define MSG_DEBUG_VARIABLE_STR "Variable"
#define MSG_DEBUG_VALUE_STR "Value"
#define MSG_DEBUG_CALL_STR "Called by"
#define MSG_TEMPLATE_AUTHOR_STR "Author: %s"
#define MSG_TEMPLATE_DATE_STR "Date:   %s"
#define MSG_TEMPLATE_TARGET_STR "System: AmigaOS %s or newer"
#define MSG_E_NONE_STR "no error"
#define MSG_E_MEMORY_STR "out of memory"
#define MSG_E_SYNTAX_STR "syntax error at"
#define MSG_E_EXPRESSION_STR "expression expected at"
#define MSG_E_EXPECTED_STR "expected:"
#define MSG_E_NO_END_STR "block without end:"
#define MSG_E_NO_START_STR "end without block:"
#define MSG_E_NESTING_STR "nested too deep"
#define MSG_E_TYPE_STR "type mismatch:"
#define MSG_E_LABEL_UNKNOWN_STR "label not found:"
#define MSG_E_LABEL_TWICE_STR "label defined twice:"
#define MSG_E_NAME_UNKNOWN_STR "unknown name:"
#define MSG_E_NAME_TWICE_STR "name defined twice:"
#define MSG_E_ARGUMENTS_STR "wrong number of arguments:"
#define MSG_E_NOT_CALLABLE_STR "cannot be called from BASIC:"
#define MSG_E_TYPE_UNKNOWN_STR "unknown type:"
#define MSG_E_NOT_A_CLASS_STR "not a class:"
#define MSG_E_COMBINATION_STR "arguments do not go together:"
#define MSG_MENU_QBASIC_STR "Convert QBasic program..."
#define MSG_ASL_QBASIC_STR "Choose QBasic programs"
#define MSG_STATUS_QBASIC_STR "%s is a new text, not saved yet. Changes: %ld"
#define MSG_ERR_QBINARY_STR "%s is not saved as text. In QuickBASIC: Save As, Text"
#define MSG_Q_RENAMED_STR "%s is a word of MUIBasic5, the name has got a digit"
#define MSG_Q_LEFT_OUT_STR "%s is for the hardware of a PC and was left out"
#define MSG_Q_ZERO_STR "%s reads the hardware of a PC and is always 0 now"
#define MSG_Q_MISSING_STR "%s is not there in MUIBasic5 yet"
#define MSG_Q_DELAY_STR "%s ... NEXT without anything inside is a pause now, 10000 rounds last one second"
#define MSG_Q_INCLUDE_STR "%s: convert this file, too, and insert it by hand"
#define MSG_PREFS_EDITOR_STR "Editor"
#define MSG_PREFS_KEYWORDS_STR "_Keywords"
#define MSG_PREFS_TEXTS_STR "_Texts"
#define MSG_PREFS_NUMBERS_STR "Num_bers"
#define MSG_PREFS_COMMENTS_STR "Co_mments"
#define MSG_PREFS_HOVER_STR "S_yntax of the word below the mouse in the status line"
#define MSG_PREFS_FACTORY_STR "_Default colours"
#define MSG_NEW_TITLE_STR "New program"
#define MSG_NEW_LANGUAGE_STR "Language"
#define MSG_NEW_SYSTEM_STR "System"
#define MSG_NEW_OK_STR "_Create"
#define MSG_E_NO_NAME_STR "name expected at"
#define MSG_E_NO_VARIABLE_STR "variable expected at"
#define MSG_E_NO_ARRAY_STR "array expected at"
#define MSG_E_NO_LABEL_STR "label expected at"
#define MSG_E_NO_LETTER_STR "letter expected at"
#define MSG_E_RECORDS_STR "records of different types:"
#define MSG_E_MACHINE_STR "machine code:"
#define MSG_LINE_END_STR "the end of the line"
#define MSG_TEXT_EXPECTED_STR "text expected"
#define MSG_NUMBER_EXPECTED_STR "number expected"
#define MSG_INTEGER_EXPECTED_STR "INTEGER expected"
#define MSG_LONG_EXPECTED_STR "LONG expected"
#define MSG_SINGLE_EXPECTED_STR "SINGLE expected"
#define MSG_DOUBLE_EXPECTED_STR "DOUBLE expected"
#define MSG_ZERO_OR_ONE_STR "0 or 1"
#define MSG_PREFS_CAPITALS_STR "Keywords in capitals _when a program is loaded and after RETURN"
#define MSG_MENU_GOTO_STR "Go to line..."
#define MSG_GOTO_TITLE_STR "Go to line"
#define MSG_GOTO_LINE_STR "Line (1 to %ld):"
#define MSG_GOTO_OK_STR "_Go"
#define MSG_COMMANDS_OK_STR "_OK"
#define MSG_GUI_TITLE_STR "MUI GUI builder: %s%s"
#define MSG_GUI_NEW_STR "_New"
#define MSG_GUI_OPEN_STR "_Open..."
#define MSG_GUI_SAVE_STR "_Save"
#define MSG_GUI_SAVEAS_STR "Save _as..."
#define MSG_GUI_UNDO_STR "_Undo"
#define MSG_GUI_PREVIEW_STR "Pre_view"
#define MSG_GUI_PROGRAM_STR "_Program"
#define MSG_GUI_INSERT_STR "Insert"
#define MSG_GUI_OBJECTS_STR "Objects"
#define MSG_GUI_PROPERTIES_STR "Properties"
#define MSG_GUI_UP_STR "Up"
#define MSG_GUI_DOWN_STR "Down"
#define MSG_GUI_TWICE_STR "Double"
#define MSG_GUI_DELETE_STR "Delete"
#define MSG_GUI_NAME_STR "Name"
#define MSG_GUI_UNTITLED_STR "untitled"
#define MSG_GUI_ENTRIES_STR "First|Second"
#define MSG_GUI_ASL_OPEN_STR "Open user interface"
#define MSG_GUI_ASL_SAVE_STR "Save user interface as"
#define MSG_GUI_HINT_EVENT_STR "Name of a SUB. It is added to the program if it is missing.\n*QUIT ends the program, *CLOSE closes the window,\n*OPEN and a name opens a window."
#define MSG_GUI_HINT_ENTRIES_STR "Several entries with | between them: red|green|blue"
#define MSG_GUI_READY_STR "Choose an object, then insert, change or move."
#define MSG_GUI_NO_PLACE_STR "There is no place for it here."
#define MSG_GUI_NO_PREVIEW_STR "MUI cannot show this window."
#define MSG_GUI_BAD_FILE_STR "%s, line %ld: this is no user interface (%s)."
#define MSG_GUI_BAD_STR "%s %s: %s"
#define MSG_GUI_MADE_STR "%s: the user interface is up to date."
#define MSG_GUI_SAVED_STR "%s is saved."
#define MSG_GUIK_APPLICATION_STR "Application"
#define MSG_GUIK_WINDOW_STR "Window"
#define MSG_GUIK_GROUP_STR "Group"
#define MSG_GUIK_REGISTER_STR "Register"
#define MSG_GUIK_LABEL_STR "Label"
#define MSG_GUIK_TEXT_STR "Text"
#define MSG_GUIK_BUTTON_STR "Button"
#define MSG_GUIK_STRING_STR "String"
#define MSG_GUIK_CHECK_STR "Checkmark"
#define MSG_GUIK_CYCLE_STR "Cycle"
#define MSG_GUIK_RADIO_STR "Radio buttons"
#define MSG_GUIK_SLIDER_STR "Slider"
#define MSG_GUIK_GAUGE_STR "Gauge"
#define MSG_GUIK_LIST_STR "List"
#define MSG_GUIK_SPACE_STR "Space"
#define MSG_GUIK_LINE_STR "Line"
#define MSG_GUIK_MENUS_STR "Menus"
#define MSG_GUIK_MENU_STR "Menu"
#define MSG_GUIK_ITEM_STR "Menu item"
#define MSG_GUIK_SEPARATOR_STR "Separator"
#define MSG_GUIP_TITLE_STR "Title"
#define MSG_GUIP_VERSION_STR "Version"
#define MSG_GUIP_AUTHOR_STR "Author"
#define MSG_GUIP_COPYRIGHT_STR "Copyright"
#define MSG_GUIP_DESCRIPTION_STR "Description"
#define MSG_GUIP_BASE_STR "Name for ARexx"
#define MSG_GUIP_DIRECTION_STR "Direction"
#define MSG_GUIP_OPEN_STR "Open at the start"
#define MSG_GUIP_ONCLOSE_STR "When closed"
#define MSG_GUIP_ID_STR "ID of the window"
#define MSG_GUIP_COLUMNS_STR "Columns"
#define MSG_GUIP_FRAME_STR "Frame"
#define MSG_GUIP_SAMESIZE_STR "Same size"
#define MSG_GUIP_SPACING_STR "Gap in pixels"
#define MSG_GUIP_TITLES_STR "Titles"
#define MSG_GUIP_TEXT_STR "Text"
#define MSG_GUIP_ALIGN_STR "Alignment"
#define MSG_GUIP_ONCLICK_STR "When clicked"
#define MSG_GUIP_MAXLEN_STR "Most letters"
#define MSG_GUIP_ACCEPT_STR "Only these letters"
#define MSG_GUIP_SECRET_STR "Hidden"
#define MSG_GUIP_ONENTER_STR "On RETURN"
#define MSG_GUIP_CHECKED_STR "Checked"
#define MSG_GUIP_ONCHANGE_STR "When changed"
#define MSG_GUIP_ENTRIES_STR "Entries"
#define MSG_GUIP_ACTIVE_STR "Chosen entry"
#define MSG_GUIP_MIN_STR "Smallest value"
#define MSG_GUIP_MAX_STR "Greatest value"
#define MSG_GUIP_VALUE_STR "Value"
#define MSG_GUIP_ONSELECT_STR "When chosen"
#define MSG_GUIP_ONDOUBLECLICK_STR "On a double click"
#define MSG_GUIP_KEY_STR "Shortcut"
#define MSG_GUIP_CHECKABLE_STR "With checkmark"
#define MSG_GUIP_DISABLED_STR "Disabled"
#define MSG_GUIP_ONCHOOSE_STR "When chosen"
#define MSG_GUIP_HELP_STR "Bubble help"
#define MSG_GUIP_WEIGHT_STR "Weight"
#define MSG_GUIP_WIDTH_STR "Width in pixels"
#define MSG_GUIP_HEIGHT_STR "Height in pixels"
#define MSG_GUIC_VERTICAL_STR "vertical"
#define MSG_GUIC_HORIZONTAL_STR "horizontal"
#define MSG_GUIC_LEFT_STR "left"
#define MSG_GUIC_CENTER_STR "center"
#define MSG_GUIC_RIGHT_STR "right"
#define MSG_GUIW_NAME_STR "this is no name"
#define MSG_GUIW_KEYWORD_STR "the name is a word of BASIC"
#define MSG_GUIW_TWICE_STR "two things have this name"
#define MSG_GUIW_WINDOW_STR "there is no window"
#define MSG_GUIW_EVENT_STR "this event is not known"
#define MSG_GUIW_NUMBER_STR "this is no number"
#define MSG_GUIW_RESERVED_STR "names with GUI or MUI in front are taken"
#define MSG_REQ_INTHEWAY_STR "\033b%s\033n is there already, but it is not a compiled program,\nperhaps the old program of AmigaBASIC.\nIt stays as it is.\nPlease choose another name for the new program."
#define MSG_REQ_INTHEWAY_GADS_STR "*Choose _name...|_Cancel"
#define MSG_ASL_PROGRAM_STR "Save program as"
#define MSG_GUI_WRAP_STR "Put in a group"
#define MSG_GUI_UNWRAP_STR "Remove group"
#define MSG_GUI_WRAPPED_STR "%s is in a new group now. Its properties are on the right."
#define MSG_GUI_UNWRAPPED_STR "The group is gone, its contents have stayed."
#define MSG_GUI_NO_WRAP_STR "%s cannot be in a group. Choose a list, a button or something like that."
#define MSG_GUI_NO_UNWRAP_STR "%s is no group. Choose the line of the group."
#define MSG_GUI_NO_PAGE_STR "This group is a page of a register. Without the register it can go."
#define MSG_GUI_NO_UP_STR "%s is at the top already. Choose what you want to move."
#define MSG_GUI_NO_DOWN_STR "%s is at the bottom already. Choose what you want to move."
#define MSG_GUI_NO_DROP_STR "%s has no place there. Lists, buttons and so on belong in windows or groups."
#define MSG_GUI_NO_WINDOW_STR "%s needs a window. Insert a window first."
#define MSG_GUI_ONLY_ONE_STR "%s is there only once. Choose a line below it."
#define MSG_GUI_HINT_TREE_STR "Drag a line to another place with the mouse.\nBelow the line of a group it goes into the group."
#define MSG_MANUAL_FILE_STR "Help/MUIBasic5.english.guide"

#endif /* MUIBasic5_STRINGS */


/****************************************************************************/


#ifdef MUIBasic5_ARRAY

struct MUIBasic5_ArrayType
{
    LONG   cca_ID;
    STRPTR cca_Str;
};

static const struct MUIBasic5_ArrayType MUIBasic5_Array[] =
{
    { MSG_MENU_PROJECT, (STRPTR)MSG_MENU_PROJECT_STR },
    { MSG_MENU_NEW, (STRPTR)MSG_MENU_NEW_STR },
    { MSG_MENU_NEW3, (STRPTR)MSG_MENU_NEW3_STR },
    { MSG_MENU_NEW2, (STRPTR)MSG_MENU_NEW2_STR },
    { MSG_MENU_OPEN, (STRPTR)MSG_MENU_OPEN_STR },
    { MSG_MENU_SAVE, (STRPTR)MSG_MENU_SAVE_STR },
    { MSG_MENU_SAVEAS, (STRPTR)MSG_MENU_SAVEAS_STR },
    { MSG_MENU_QUIT, (STRPTR)MSG_MENU_QUIT_STR },
    { MSG_MENU_EDIT, (STRPTR)MSG_MENU_EDIT_STR },
    { MSG_MENU_UNDO, (STRPTR)MSG_MENU_UNDO_STR },
    { MSG_MENU_REDO, (STRPTR)MSG_MENU_REDO_STR },
    { MSG_MENU_CUT, (STRPTR)MSG_MENU_CUT_STR },
    { MSG_MENU_COPY, (STRPTR)MSG_MENU_COPY_STR },
    { MSG_MENU_PASTE, (STRPTR)MSG_MENU_PASTE_STR },
    { MSG_MENU_FIND, (STRPTR)MSG_MENU_FIND_STR },
    { MSG_MENU_FINDNEXT, (STRPTR)MSG_MENU_FINDNEXT_STR },
    { MSG_MENU_REPLACE, (STRPTR)MSG_MENU_REPLACE_STR },
    { MSG_MENU_BUILD, (STRPTR)MSG_MENU_BUILD_STR },
    { MSG_MENU_RUN, (STRPTR)MSG_MENU_RUN_STR },
    { MSG_MENU_COMPILE, (STRPTR)MSG_MENU_COMPILE_STR },
    { MSG_MENU_FPU, (STRPTR)MSG_MENU_FPU_STR },
    { MSG_MENU_DEBUG, (STRPTR)MSG_MENU_DEBUG_STR },
    { MSG_MENU_STOP, (STRPTR)MSG_MENU_STOP_STR },
    { MSG_MENU_DIRECT, (STRPTR)MSG_MENU_DIRECT_STR },
    { MSG_MENU_TOOLS, (STRPTR)MSG_MENU_TOOLS_STR },
    { MSG_MENU_FDCONVERT, (STRPTR)MSG_MENU_FDCONVERT_STR },
    { MSG_MENU_MUIGUI, (STRPTR)MSG_MENU_MUIGUI_STR },
    { MSG_MENU_REACTION, (STRPTR)MSG_MENU_REACTION_STR },
    { MSG_MENU_GADTOOLS, (STRPTR)MSG_MENU_GADTOOLS_STR },
    { MSG_MENU_PREFS, (STRPTR)MSG_MENU_PREFS_STR },
    { MSG_MENU_PREFERENCES, (STRPTR)MSG_MENU_PREFERENCES_STR },
    { MSG_MENU_PREFS_SAVE, (STRPTR)MSG_MENU_PREFS_SAVE_STR },
    { MSG_MENU_PREFS_SAVEAS, (STRPTR)MSG_MENU_PREFS_SAVEAS_STR },
    { MSG_MENU_PREFS_LOAD, (STRPTR)MSG_MENU_PREFS_LOAD_STR },
    { MSG_MENU_PREFS_MUI, (STRPTR)MSG_MENU_PREFS_MUI_STR },
    { MSG_MENU_HELP, (STRPTR)MSG_MENU_HELP_STR },
    { MSG_MENU_MANUAL, (STRPTR)MSG_MENU_MANUAL_STR },
    { MSG_MENU_COMMANDS, (STRPTR)MSG_MENU_COMMANDS_STR },
    { MSG_MENU_ABOUT, (STRPTR)MSG_MENU_ABOUT_STR },
    { MSG_MENU_ABOUTMUI, (STRPTR)MSG_MENU_ABOUTMUI_STR },
    { MSG_HELP_NEW, (STRPTR)MSG_HELP_NEW_STR },
    { MSG_HELP_OPEN, (STRPTR)MSG_HELP_OPEN_STR },
    { MSG_HELP_SAVE, (STRPTR)MSG_HELP_SAVE_STR },
    { MSG_HELP_UNDO, (STRPTR)MSG_HELP_UNDO_STR },
    { MSG_HELP_REDO, (STRPTR)MSG_HELP_REDO_STR },
    { MSG_HELP_CUT, (STRPTR)MSG_HELP_CUT_STR },
    { MSG_HELP_COPY, (STRPTR)MSG_HELP_COPY_STR },
    { MSG_HELP_PASTE, (STRPTR)MSG_HELP_PASTE_STR },
    { MSG_HELP_FIND, (STRPTR)MSG_HELP_FIND_STR },
    { MSG_HELP_BUILD, (STRPTR)MSG_HELP_BUILD_STR },
    { MSG_HELP_RUN, (STRPTR)MSG_HELP_RUN_STR },
    { MSG_HELP_COMMANDS, (STRPTR)MSG_HELP_COMMANDS_STR },
    { MSG_UNTITLED, (STRPTR)MSG_UNTITLED_STR },
    { MSG_LIST_FILE, (STRPTR)MSG_LIST_FILE_STR },
    { MSG_LIST_LINE, (STRPTR)MSG_LIST_LINE_STR },
    { MSG_LIST_MESSAGE, (STRPTR)MSG_LIST_MESSAGE_STR },
    { MSG_LIST_HELP, (STRPTR)MSG_LIST_HELP_STR },
    { MSG_STATUS_READY, (STRPTR)MSG_STATUS_READY_STR },
    { MSG_STATUS_POSITION, (STRPTR)MSG_STATUS_POSITION_STR },
    { MSG_STATUS_LOADED, (STRPTR)MSG_STATUS_LOADED_STR },
    { MSG_STATUS_DETOKENISED, (STRPTR)MSG_STATUS_DETOKENISED_STR },
    { MSG_STATUS_SAVED, (STRPTR)MSG_STATUS_SAVED_STR },
    { MSG_STATUS_COMPILING, (STRPTR)MSG_STATUS_COMPILING_STR },
    { MSG_STATUS_CONVERTING, (STRPTR)MSG_STATUS_CONVERTING_STR },
    { MSG_STATUS_COMPILED, (STRPTR)MSG_STATUS_COMPILED_STR },
    { MSG_STATUS_COMPILED_MESSAGES, (STRPTR)MSG_STATUS_COMPILED_MESSAGES_STR },
    { MSG_STATUS_STARTED, (STRPTR)MSG_STATUS_STARTED_STR },
    { MSG_STATUS_FAILED, (STRPTR)MSG_STATUS_FAILED_STR },
    { MSG_STATUS_CONVERTED, (STRPTR)MSG_STATUS_CONVERTED_STR },
    { MSG_STATUS_BUSY, (STRPTR)MSG_STATUS_BUSY_STR },
    { MSG_STATUS_NOTFOUND, (STRPTR)MSG_STATUS_NOTFOUND_STR },
    { MSG_STATUS_REPLACED, (STRPTR)MSG_STATUS_REPLACED_STR },
    { MSG_STATUS_PREFS_SAVED, (STRPTR)MSG_STATUS_PREFS_SAVED_STR },
    { MSG_ASL_OPEN, (STRPTR)MSG_ASL_OPEN_STR },
    { MSG_ASL_SAVE, (STRPTR)MSG_ASL_SAVE_STR },
    { MSG_ASL_FD, (STRPTR)MSG_ASL_FD_STR },
    { MSG_ASL_PREFS_LOAD, (STRPTR)MSG_ASL_PREFS_LOAD_STR },
    { MSG_ASL_PREFS_SAVE, (STRPTR)MSG_ASL_PREFS_SAVE_STR },
    { MSG_REQ_OK, (STRPTR)MSG_REQ_OK_STR },
    { MSG_REQ_UNSAVED, (STRPTR)MSG_REQ_UNSAVED_STR },
    { MSG_REQ_UNSAVED_GADS, (STRPTR)MSG_REQ_UNSAVED_GADS_STR },
    { MSG_REQ_QUIT, (STRPTR)MSG_REQ_QUIT_STR },
    { MSG_REQ_QUIT_GADS, (STRPTR)MSG_REQ_QUIT_GADS_STR },
    { MSG_REQ_QUIT_UNSAVED, (STRPTR)MSG_REQ_QUIT_UNSAVED_STR },
    { MSG_REQ_QUIT_UNSAVED_GADS, (STRPTR)MSG_REQ_QUIT_UNSAVED_GADS_STR },
    { MSG_REQ_OVERWRITE, (STRPTR)MSG_REQ_OVERWRITE_STR },
    { MSG_REQ_OVERWRITE_GADS, (STRPTR)MSG_REQ_OVERWRITE_GADS_STR },
    { MSG_REQ_SAVEFIRST, (STRPTR)MSG_REQ_SAVEFIRST_STR },
    { MSG_REQ_NOPROGRAM, (STRPTR)MSG_REQ_NOPROGRAM_STR },
    { MSG_REQ_NO68000FPU, (STRPTR)MSG_REQ_NO68000FPU_STR },
    { MSG_REQ_NOMANUAL, (STRPTR)MSG_REQ_NOMANUAL_STR },
    { MSG_REQ_NOCOMMANDS, (STRPTR)MSG_REQ_NOCOMMANDS_STR },
    { MSG_REQ_ABOUT, (STRPTR)MSG_REQ_ABOUT_STR },
    { MSG_ERR_READ, (STRPTR)MSG_ERR_READ_STR },
    { MSG_ERR_WRITE, (STRPTR)MSG_ERR_WRITE_STR },
    { MSG_ERR_DAMAGED, (STRPTR)MSG_ERR_DAMAGED_STR },
    { MSG_ERR_MEMORY, (STRPTR)MSG_ERR_MEMORY_STR },
    { MSG_ERR_START, (STRPTR)MSG_ERR_START_STR },
    { MSG_FIND_TITLE, (STRPTR)MSG_FIND_TITLE_STR },
    { MSG_FIND_TEXT, (STRPTR)MSG_FIND_TEXT_STR },
    { MSG_FIND_REPLACE, (STRPTR)MSG_FIND_REPLACE_STR },
    { MSG_FIND_CASE, (STRPTR)MSG_FIND_CASE_STR },
    { MSG_FIND_NEXT, (STRPTR)MSG_FIND_NEXT_STR },
    { MSG_FIND_REPLACE_ONE, (STRPTR)MSG_FIND_REPLACE_ONE_STR },
    { MSG_FIND_REPLACE_ALL, (STRPTR)MSG_FIND_REPLACE_ALL_STR },
    { MSG_PREFS_TITLE, (STRPTR)MSG_PREFS_TITLE_STR },
    { MSG_PREFS_AUTHOR, (STRPTR)MSG_PREFS_AUTHOR_STR },
    { MSG_PREFS_NAME, (STRPTR)MSG_PREFS_NAME_STR },
    { MSG_PREFS_COMPANY, (STRPTR)MSG_PREFS_COMPANY_STR },
    { MSG_PREFS_EMAIL, (STRPTR)MSG_PREFS_EMAIL_STR },
    { MSG_PREFS_COMPILER, (STRPTR)MSG_PREFS_COMPILER_STR },
    { MSG_PREFS_CPU, (STRPTR)MSG_PREFS_CPU_STR },
    { MSG_PREFS_FPU, (STRPTR)MSG_PREFS_FPU_STR },
    { MSG_PREFS_OPTIMISE, (STRPTR)MSG_PREFS_OPTIMISE_STR },
    { MSG_PREFS_OPT0, (STRPTR)MSG_PREFS_OPT0_STR },
    { MSG_PREFS_OPT1, (STRPTR)MSG_PREFS_OPT1_STR },
    { MSG_PREFS_OPT2, (STRPTR)MSG_PREFS_OPT2_STR },
    { MSG_PREFS_DIALECT, (STRPTR)MSG_PREFS_DIALECT_STR },
    { MSG_PREFS_DIALECT_AUTO, (STRPTR)MSG_PREFS_DIALECT_AUTO_STR },
    { MSG_PREFS_FILES, (STRPTR)MSG_PREFS_FILES_STR },
    { MSG_PREFS_PATH, (STRPTR)MSG_PREFS_PATH_STR },
    { MSG_PREFS_SAVE, (STRPTR)MSG_PREFS_SAVE_STR },
    { MSG_PREFS_USE, (STRPTR)MSG_PREFS_USE_STR },
    { MSG_PREFS_CANCEL, (STRPTR)MSG_PREFS_CANCEL_STR },
    { MSG_COMMANDS_TITLE, (STRPTR)MSG_COMMANDS_TITLE_STR },
    { MSG_COMMANDS_FILTER, (STRPTR)MSG_COMMANDS_FILTER_STR },
    { MSG_COMMANDS_HINT, (STRPTR)MSG_COMMANDS_HINT_STR },
    { MSG_COMMANDS_FILE, (STRPTR)MSG_COMMANDS_FILE_STR },
    { MSG_DEBUG_TITLE, (STRPTR)MSG_DEBUG_TITLE_STR },
    { MSG_DEBUG_IDLE, (STRPTR)MSG_DEBUG_IDLE_STR },
    { MSG_DEBUG_RUNNING, (STRPTR)MSG_DEBUG_RUNNING_STR },
    { MSG_DEBUG_ENDED, (STRPTR)MSG_DEBUG_ENDED_STR },
    { MSG_DEBUG_AT, (STRPTR)MSG_DEBUG_AT_STR },
    { MSG_DEBUG_BREAKPOINT, (STRPTR)MSG_DEBUG_BREAKPOINT_STR },
    { MSG_DEBUG_PAUSED, (STRPTR)MSG_DEBUG_PAUSED_STR },
    { MSG_DEBUG_STOP, (STRPTR)MSG_DEBUG_STOP_STR },
    { MSG_DEBUG_ERROR, (STRPTR)MSG_DEBUG_ERROR_STR },
    { MSG_DEBUG_WINDOW, (STRPTR)MSG_DEBUG_WINDOW_STR },
    { MSG_DEBUG_GO, (STRPTR)MSG_DEBUG_GO_STR },
    { MSG_DEBUG_STEP, (STRPTR)MSG_DEBUG_STEP_STR },
    { MSG_DEBUG_OVER, (STRPTR)MSG_DEBUG_OVER_STR },
    { MSG_DEBUG_OUT, (STRPTR)MSG_DEBUG_OUT_STR },
    { MSG_DEBUG_PAUSE, (STRPTR)MSG_DEBUG_PAUSE_STR },
    { MSG_DEBUG_END, (STRPTR)MSG_DEBUG_END_STR },
    { MSG_DEBUG_FOLLOW, (STRPTR)MSG_DEBUG_FOLLOW_STR },
    { MSG_DEBUG_SUB, (STRPTR)MSG_DEBUG_SUB_STR },
    { MSG_DEBUG_VARIABLE, (STRPTR)MSG_DEBUG_VARIABLE_STR },
    { MSG_DEBUG_VALUE, (STRPTR)MSG_DEBUG_VALUE_STR },
    { MSG_DEBUG_CALL, (STRPTR)MSG_DEBUG_CALL_STR },
    { MSG_TEMPLATE_AUTHOR, (STRPTR)MSG_TEMPLATE_AUTHOR_STR },
    { MSG_TEMPLATE_DATE, (STRPTR)MSG_TEMPLATE_DATE_STR },
    { MSG_TEMPLATE_TARGET, (STRPTR)MSG_TEMPLATE_TARGET_STR },
    { MSG_E_NONE, (STRPTR)MSG_E_NONE_STR },
    { MSG_E_MEMORY, (STRPTR)MSG_E_MEMORY_STR },
    { MSG_E_SYNTAX, (STRPTR)MSG_E_SYNTAX_STR },
    { MSG_E_EXPRESSION, (STRPTR)MSG_E_EXPRESSION_STR },
    { MSG_E_EXPECTED, (STRPTR)MSG_E_EXPECTED_STR },
    { MSG_E_NO_END, (STRPTR)MSG_E_NO_END_STR },
    { MSG_E_NO_START, (STRPTR)MSG_E_NO_START_STR },
    { MSG_E_NESTING, (STRPTR)MSG_E_NESTING_STR },
    { MSG_E_TYPE, (STRPTR)MSG_E_TYPE_STR },
    { MSG_E_LABEL_UNKNOWN, (STRPTR)MSG_E_LABEL_UNKNOWN_STR },
    { MSG_E_LABEL_TWICE, (STRPTR)MSG_E_LABEL_TWICE_STR },
    { MSG_E_NAME_UNKNOWN, (STRPTR)MSG_E_NAME_UNKNOWN_STR },
    { MSG_E_NAME_TWICE, (STRPTR)MSG_E_NAME_TWICE_STR },
    { MSG_E_ARGUMENTS, (STRPTR)MSG_E_ARGUMENTS_STR },
    { MSG_E_NOT_CALLABLE, (STRPTR)MSG_E_NOT_CALLABLE_STR },
    { MSG_E_TYPE_UNKNOWN, (STRPTR)MSG_E_TYPE_UNKNOWN_STR },
    { MSG_E_NOT_A_CLASS, (STRPTR)MSG_E_NOT_A_CLASS_STR },
    { MSG_E_COMBINATION, (STRPTR)MSG_E_COMBINATION_STR },
    { MSG_MENU_QBASIC, (STRPTR)MSG_MENU_QBASIC_STR },
    { MSG_ASL_QBASIC, (STRPTR)MSG_ASL_QBASIC_STR },
    { MSG_STATUS_QBASIC, (STRPTR)MSG_STATUS_QBASIC_STR },
    { MSG_ERR_QBINARY, (STRPTR)MSG_ERR_QBINARY_STR },
    { MSG_Q_RENAMED, (STRPTR)MSG_Q_RENAMED_STR },
    { MSG_Q_LEFT_OUT, (STRPTR)MSG_Q_LEFT_OUT_STR },
    { MSG_Q_ZERO, (STRPTR)MSG_Q_ZERO_STR },
    { MSG_Q_MISSING, (STRPTR)MSG_Q_MISSING_STR },
    { MSG_Q_DELAY, (STRPTR)MSG_Q_DELAY_STR },
    { MSG_Q_INCLUDE, (STRPTR)MSG_Q_INCLUDE_STR },
    { MSG_PREFS_EDITOR, (STRPTR)MSG_PREFS_EDITOR_STR },
    { MSG_PREFS_KEYWORDS, (STRPTR)MSG_PREFS_KEYWORDS_STR },
    { MSG_PREFS_TEXTS, (STRPTR)MSG_PREFS_TEXTS_STR },
    { MSG_PREFS_NUMBERS, (STRPTR)MSG_PREFS_NUMBERS_STR },
    { MSG_PREFS_COMMENTS, (STRPTR)MSG_PREFS_COMMENTS_STR },
    { MSG_PREFS_HOVER, (STRPTR)MSG_PREFS_HOVER_STR },
    { MSG_PREFS_FACTORY, (STRPTR)MSG_PREFS_FACTORY_STR },
    { MSG_NEW_TITLE, (STRPTR)MSG_NEW_TITLE_STR },
    { MSG_NEW_LANGUAGE, (STRPTR)MSG_NEW_LANGUAGE_STR },
    { MSG_NEW_SYSTEM, (STRPTR)MSG_NEW_SYSTEM_STR },
    { MSG_NEW_OK, (STRPTR)MSG_NEW_OK_STR },
    { MSG_E_NO_NAME, (STRPTR)MSG_E_NO_NAME_STR },
    { MSG_E_NO_VARIABLE, (STRPTR)MSG_E_NO_VARIABLE_STR },
    { MSG_E_NO_ARRAY, (STRPTR)MSG_E_NO_ARRAY_STR },
    { MSG_E_NO_LABEL, (STRPTR)MSG_E_NO_LABEL_STR },
    { MSG_E_NO_LETTER, (STRPTR)MSG_E_NO_LETTER_STR },
    { MSG_E_RECORDS, (STRPTR)MSG_E_RECORDS_STR },
    { MSG_E_MACHINE, (STRPTR)MSG_E_MACHINE_STR },
    { MSG_LINE_END, (STRPTR)MSG_LINE_END_STR },
    { MSG_TEXT_EXPECTED, (STRPTR)MSG_TEXT_EXPECTED_STR },
    { MSG_NUMBER_EXPECTED, (STRPTR)MSG_NUMBER_EXPECTED_STR },
    { MSG_INTEGER_EXPECTED, (STRPTR)MSG_INTEGER_EXPECTED_STR },
    { MSG_LONG_EXPECTED, (STRPTR)MSG_LONG_EXPECTED_STR },
    { MSG_SINGLE_EXPECTED, (STRPTR)MSG_SINGLE_EXPECTED_STR },
    { MSG_DOUBLE_EXPECTED, (STRPTR)MSG_DOUBLE_EXPECTED_STR },
    { MSG_ZERO_OR_ONE, (STRPTR)MSG_ZERO_OR_ONE_STR },
    { MSG_PREFS_CAPITALS, (STRPTR)MSG_PREFS_CAPITALS_STR },
    { MSG_MENU_GOTO, (STRPTR)MSG_MENU_GOTO_STR },
    { MSG_GOTO_TITLE, (STRPTR)MSG_GOTO_TITLE_STR },
    { MSG_GOTO_LINE, (STRPTR)MSG_GOTO_LINE_STR },
    { MSG_GOTO_OK, (STRPTR)MSG_GOTO_OK_STR },
    { MSG_COMMANDS_OK, (STRPTR)MSG_COMMANDS_OK_STR },
    { MSG_GUI_TITLE, (STRPTR)MSG_GUI_TITLE_STR },
    { MSG_GUI_NEW, (STRPTR)MSG_GUI_NEW_STR },
    { MSG_GUI_OPEN, (STRPTR)MSG_GUI_OPEN_STR },
    { MSG_GUI_SAVE, (STRPTR)MSG_GUI_SAVE_STR },
    { MSG_GUI_SAVEAS, (STRPTR)MSG_GUI_SAVEAS_STR },
    { MSG_GUI_UNDO, (STRPTR)MSG_GUI_UNDO_STR },
    { MSG_GUI_PREVIEW, (STRPTR)MSG_GUI_PREVIEW_STR },
    { MSG_GUI_PROGRAM, (STRPTR)MSG_GUI_PROGRAM_STR },
    { MSG_GUI_INSERT, (STRPTR)MSG_GUI_INSERT_STR },
    { MSG_GUI_OBJECTS, (STRPTR)MSG_GUI_OBJECTS_STR },
    { MSG_GUI_PROPERTIES, (STRPTR)MSG_GUI_PROPERTIES_STR },
    { MSG_GUI_UP, (STRPTR)MSG_GUI_UP_STR },
    { MSG_GUI_DOWN, (STRPTR)MSG_GUI_DOWN_STR },
    { MSG_GUI_TWICE, (STRPTR)MSG_GUI_TWICE_STR },
    { MSG_GUI_DELETE, (STRPTR)MSG_GUI_DELETE_STR },
    { MSG_GUI_NAME, (STRPTR)MSG_GUI_NAME_STR },
    { MSG_GUI_UNTITLED, (STRPTR)MSG_GUI_UNTITLED_STR },
    { MSG_GUI_ENTRIES, (STRPTR)MSG_GUI_ENTRIES_STR },
    { MSG_GUI_ASL_OPEN, (STRPTR)MSG_GUI_ASL_OPEN_STR },
    { MSG_GUI_ASL_SAVE, (STRPTR)MSG_GUI_ASL_SAVE_STR },
    { MSG_GUI_HINT_EVENT, (STRPTR)MSG_GUI_HINT_EVENT_STR },
    { MSG_GUI_HINT_ENTRIES, (STRPTR)MSG_GUI_HINT_ENTRIES_STR },
    { MSG_GUI_READY, (STRPTR)MSG_GUI_READY_STR },
    { MSG_GUI_NO_PLACE, (STRPTR)MSG_GUI_NO_PLACE_STR },
    { MSG_GUI_NO_PREVIEW, (STRPTR)MSG_GUI_NO_PREVIEW_STR },
    { MSG_GUI_BAD_FILE, (STRPTR)MSG_GUI_BAD_FILE_STR },
    { MSG_GUI_BAD, (STRPTR)MSG_GUI_BAD_STR },
    { MSG_GUI_MADE, (STRPTR)MSG_GUI_MADE_STR },
    { MSG_GUI_SAVED, (STRPTR)MSG_GUI_SAVED_STR },
    { MSG_GUIK_APPLICATION, (STRPTR)MSG_GUIK_APPLICATION_STR },
    { MSG_GUIK_WINDOW, (STRPTR)MSG_GUIK_WINDOW_STR },
    { MSG_GUIK_GROUP, (STRPTR)MSG_GUIK_GROUP_STR },
    { MSG_GUIK_REGISTER, (STRPTR)MSG_GUIK_REGISTER_STR },
    { MSG_GUIK_LABEL, (STRPTR)MSG_GUIK_LABEL_STR },
    { MSG_GUIK_TEXT, (STRPTR)MSG_GUIK_TEXT_STR },
    { MSG_GUIK_BUTTON, (STRPTR)MSG_GUIK_BUTTON_STR },
    { MSG_GUIK_STRING, (STRPTR)MSG_GUIK_STRING_STR },
    { MSG_GUIK_CHECK, (STRPTR)MSG_GUIK_CHECK_STR },
    { MSG_GUIK_CYCLE, (STRPTR)MSG_GUIK_CYCLE_STR },
    { MSG_GUIK_RADIO, (STRPTR)MSG_GUIK_RADIO_STR },
    { MSG_GUIK_SLIDER, (STRPTR)MSG_GUIK_SLIDER_STR },
    { MSG_GUIK_GAUGE, (STRPTR)MSG_GUIK_GAUGE_STR },
    { MSG_GUIK_LIST, (STRPTR)MSG_GUIK_LIST_STR },
    { MSG_GUIK_SPACE, (STRPTR)MSG_GUIK_SPACE_STR },
    { MSG_GUIK_LINE, (STRPTR)MSG_GUIK_LINE_STR },
    { MSG_GUIK_MENUS, (STRPTR)MSG_GUIK_MENUS_STR },
    { MSG_GUIK_MENU, (STRPTR)MSG_GUIK_MENU_STR },
    { MSG_GUIK_ITEM, (STRPTR)MSG_GUIK_ITEM_STR },
    { MSG_GUIK_SEPARATOR, (STRPTR)MSG_GUIK_SEPARATOR_STR },
    { MSG_GUIP_TITLE, (STRPTR)MSG_GUIP_TITLE_STR },
    { MSG_GUIP_VERSION, (STRPTR)MSG_GUIP_VERSION_STR },
    { MSG_GUIP_AUTHOR, (STRPTR)MSG_GUIP_AUTHOR_STR },
    { MSG_GUIP_COPYRIGHT, (STRPTR)MSG_GUIP_COPYRIGHT_STR },
    { MSG_GUIP_DESCRIPTION, (STRPTR)MSG_GUIP_DESCRIPTION_STR },
    { MSG_GUIP_BASE, (STRPTR)MSG_GUIP_BASE_STR },
    { MSG_GUIP_DIRECTION, (STRPTR)MSG_GUIP_DIRECTION_STR },
    { MSG_GUIP_OPEN, (STRPTR)MSG_GUIP_OPEN_STR },
    { MSG_GUIP_ONCLOSE, (STRPTR)MSG_GUIP_ONCLOSE_STR },
    { MSG_GUIP_ID, (STRPTR)MSG_GUIP_ID_STR },
    { MSG_GUIP_COLUMNS, (STRPTR)MSG_GUIP_COLUMNS_STR },
    { MSG_GUIP_FRAME, (STRPTR)MSG_GUIP_FRAME_STR },
    { MSG_GUIP_SAMESIZE, (STRPTR)MSG_GUIP_SAMESIZE_STR },
    { MSG_GUIP_SPACING, (STRPTR)MSG_GUIP_SPACING_STR },
    { MSG_GUIP_TITLES, (STRPTR)MSG_GUIP_TITLES_STR },
    { MSG_GUIP_TEXT, (STRPTR)MSG_GUIP_TEXT_STR },
    { MSG_GUIP_ALIGN, (STRPTR)MSG_GUIP_ALIGN_STR },
    { MSG_GUIP_ONCLICK, (STRPTR)MSG_GUIP_ONCLICK_STR },
    { MSG_GUIP_MAXLEN, (STRPTR)MSG_GUIP_MAXLEN_STR },
    { MSG_GUIP_ACCEPT, (STRPTR)MSG_GUIP_ACCEPT_STR },
    { MSG_GUIP_SECRET, (STRPTR)MSG_GUIP_SECRET_STR },
    { MSG_GUIP_ONENTER, (STRPTR)MSG_GUIP_ONENTER_STR },
    { MSG_GUIP_CHECKED, (STRPTR)MSG_GUIP_CHECKED_STR },
    { MSG_GUIP_ONCHANGE, (STRPTR)MSG_GUIP_ONCHANGE_STR },
    { MSG_GUIP_ENTRIES, (STRPTR)MSG_GUIP_ENTRIES_STR },
    { MSG_GUIP_ACTIVE, (STRPTR)MSG_GUIP_ACTIVE_STR },
    { MSG_GUIP_MIN, (STRPTR)MSG_GUIP_MIN_STR },
    { MSG_GUIP_MAX, (STRPTR)MSG_GUIP_MAX_STR },
    { MSG_GUIP_VALUE, (STRPTR)MSG_GUIP_VALUE_STR },
    { MSG_GUIP_ONSELECT, (STRPTR)MSG_GUIP_ONSELECT_STR },
    { MSG_GUIP_ONDOUBLECLICK, (STRPTR)MSG_GUIP_ONDOUBLECLICK_STR },
    { MSG_GUIP_KEY, (STRPTR)MSG_GUIP_KEY_STR },
    { MSG_GUIP_CHECKABLE, (STRPTR)MSG_GUIP_CHECKABLE_STR },
    { MSG_GUIP_DISABLED, (STRPTR)MSG_GUIP_DISABLED_STR },
    { MSG_GUIP_ONCHOOSE, (STRPTR)MSG_GUIP_ONCHOOSE_STR },
    { MSG_GUIP_HELP, (STRPTR)MSG_GUIP_HELP_STR },
    { MSG_GUIP_WEIGHT, (STRPTR)MSG_GUIP_WEIGHT_STR },
    { MSG_GUIP_WIDTH, (STRPTR)MSG_GUIP_WIDTH_STR },
    { MSG_GUIP_HEIGHT, (STRPTR)MSG_GUIP_HEIGHT_STR },
    { MSG_GUIC_VERTICAL, (STRPTR)MSG_GUIC_VERTICAL_STR },
    { MSG_GUIC_HORIZONTAL, (STRPTR)MSG_GUIC_HORIZONTAL_STR },
    { MSG_GUIC_LEFT, (STRPTR)MSG_GUIC_LEFT_STR },
    { MSG_GUIC_CENTER, (STRPTR)MSG_GUIC_CENTER_STR },
    { MSG_GUIC_RIGHT, (STRPTR)MSG_GUIC_RIGHT_STR },
    { MSG_GUIW_NAME, (STRPTR)MSG_GUIW_NAME_STR },
    { MSG_GUIW_KEYWORD, (STRPTR)MSG_GUIW_KEYWORD_STR },
    { MSG_GUIW_TWICE, (STRPTR)MSG_GUIW_TWICE_STR },
    { MSG_GUIW_WINDOW, (STRPTR)MSG_GUIW_WINDOW_STR },
    { MSG_GUIW_EVENT, (STRPTR)MSG_GUIW_EVENT_STR },
    { MSG_GUIW_NUMBER, (STRPTR)MSG_GUIW_NUMBER_STR },
    { MSG_GUIW_RESERVED, (STRPTR)MSG_GUIW_RESERVED_STR },
    { MSG_REQ_INTHEWAY, (STRPTR)MSG_REQ_INTHEWAY_STR },
    { MSG_REQ_INTHEWAY_GADS, (STRPTR)MSG_REQ_INTHEWAY_GADS_STR },
    { MSG_ASL_PROGRAM, (STRPTR)MSG_ASL_PROGRAM_STR },
    { MSG_GUI_WRAP, (STRPTR)MSG_GUI_WRAP_STR },
    { MSG_GUI_UNWRAP, (STRPTR)MSG_GUI_UNWRAP_STR },
    { MSG_GUI_WRAPPED, (STRPTR)MSG_GUI_WRAPPED_STR },
    { MSG_GUI_UNWRAPPED, (STRPTR)MSG_GUI_UNWRAPPED_STR },
    { MSG_GUI_NO_WRAP, (STRPTR)MSG_GUI_NO_WRAP_STR },
    { MSG_GUI_NO_UNWRAP, (STRPTR)MSG_GUI_NO_UNWRAP_STR },
    { MSG_GUI_NO_PAGE, (STRPTR)MSG_GUI_NO_PAGE_STR },
    { MSG_GUI_NO_UP, (STRPTR)MSG_GUI_NO_UP_STR },
    { MSG_GUI_NO_DOWN, (STRPTR)MSG_GUI_NO_DOWN_STR },
    { MSG_GUI_NO_DROP, (STRPTR)MSG_GUI_NO_DROP_STR },
    { MSG_GUI_NO_WINDOW, (STRPTR)MSG_GUI_NO_WINDOW_STR },
    { MSG_GUI_ONLY_ONE, (STRPTR)MSG_GUI_ONLY_ONE_STR },
    { MSG_GUI_HINT_TREE, (STRPTR)MSG_GUI_HINT_TREE_STR },
    { MSG_MANUAL_FILE, (STRPTR)MSG_MANUAL_FILE_STR },
};


#endif /* MUIBasic5_ARRAY */


/****************************************************************************/


#ifdef MUIBasic5_BLOCK

static const char MUIBasic5_Block[] =
{

     "\x00\x00\x00\x00" "\x00\x08"
    MSG_MENU_PROJECT_STR "\x00"
     "\x00\x00\x00\x01" "\x00\x04"
    MSG_MENU_NEW_STR "\x00"
     "\x00\x00\x00\x02" "\x00\x1a"
    MSG_MENU_NEW3_STR ""
     "\x00\x00\x00\x03" "\x00\x1a"
    MSG_MENU_NEW2_STR ""
     "\x00\x00\x00\x04" "\x00\x08"
    MSG_MENU_OPEN_STR "\x00"
     "\x00\x00\x00\x05" "\x00\x04"
    MSG_MENU_SAVE_STR ""
     "\x00\x00\x00\x06" "\x00\x0a"
    MSG_MENU_SAVEAS_STR ""
     "\x00\x00\x00\x07" "\x00\x04"
    MSG_MENU_QUIT_STR ""
     "\x00\x00\x00\x08" "\x00\x04"
    MSG_MENU_EDIT_STR ""
     "\x00\x00\x00\x09" "\x00\x04"
    MSG_MENU_UNDO_STR ""
     "\x00\x00\x00\x0a" "\x00\x04"
    MSG_MENU_REDO_STR ""
     "\x00\x00\x00\x0b" "\x00\x04"
    MSG_MENU_CUT_STR "\x00"
     "\x00\x00\x00\x0c" "\x00\x04"
    MSG_MENU_COPY_STR ""
     "\x00\x00\x00\x0d" "\x00\x06"
    MSG_MENU_PASTE_STR "\x00"
     "\x00\x00\x00\x0e" "\x00\x08"
    MSG_MENU_FIND_STR "\x00"
     "\x00\x00\x00\x0f" "\x00\x0a"
    MSG_MENU_FINDNEXT_STR "\x00"
     "\x00\x00\x00\x10" "\x00\x0a"
    MSG_MENU_REPLACE_STR ""
     "\x00\x00\x00\x11" "\x00\x06"
    MSG_MENU_BUILD_STR "\x00"
     "\x00\x00\x00\x12" "\x00\x0c"
    MSG_MENU_RUN_STR "\x00"
     "\x00\x00\x00\x13" "\x00\x0c"
    MSG_MENU_COMPILE_STR ""
     "\x00\x00\x00\x14" "\x00\x08"
    MSG_MENU_FPU_STR "\x00"
     "\x00\x00\x00\x15" "\x00\x10"
    MSG_MENU_DEBUG_STR "\x00"
     "\x00\x00\x00\x16" "\x00\x12"
    MSG_MENU_STOP_STR "\x00"
     "\x00\x00\x00\x17" "\x00\x0c"
    MSG_MENU_DIRECT_STR "\x00"
     "\x00\x00\x00\x18" "\x00\x06"
    MSG_MENU_TOOLS_STR "\x00"
     "\x00\x00\x00\x19" "\x00\x0c"
    MSG_MENU_FDCONVERT_STR ""
     "\x00\x00\x00\x1a" "\x00\x10"
    MSG_MENU_MUIGUI_STR "\x00"
     "\x00\x00\x00\x1b" "\x00\x14"
    MSG_MENU_REACTION_STR ""
     "\x00\x00\x00\x1c" "\x00\x14"
    MSG_MENU_GADTOOLS_STR ""
     "\x00\x00\x00\x1d" "\x00\x06"
    MSG_MENU_PREFS_STR "\x00"
     "\x00\x00\x00\x1e" "\x00\x0e"
    MSG_MENU_PREFERENCES_STR ""
     "\x00\x00\x00\x1f" "\x00\x0a"
    MSG_MENU_PREFS_SAVE_STR ""
     "\x00\x00\x00\x20" "\x00\x10"
    MSG_MENU_PREFS_SAVEAS_STR ""
     "\x00\x00\x00\x21" "\x00\x0e"
    MSG_MENU_PREFS_LOAD_STR "\x00"
     "\x00\x00\x00\x22" "\x00\x0c"
    MSG_MENU_PREFS_MUI_STR ""
     "\x00\x00\x00\x23" "\x00\x04"
    MSG_MENU_HELP_STR ""
     "\x00\x00\x00\x24" "\x00\x0a"
    MSG_MENU_MANUAL_STR "\x00"
     "\x00\x00\x00\x25" "\x00\x0c"
    MSG_MENU_COMMANDS_STR "\x00"
     "\x00\x00\x00\x26" "\x00\x12"
    MSG_MENU_ABOUT_STR ""
     "\x00\x00\x00\x27" "\x00\x0c"
    MSG_MENU_ABOUTMUI_STR ""
     "\x00\x00\x00\x28" "\x00\x10"
    MSG_HELP_NEW_STR ""
     "\x00\x00\x00\x29" "\x00\x14"
    MSG_HELP_OPEN_STR "\x00"
     "\x00\x00\x00\x2a" "\x00\x16"
    MSG_HELP_SAVE_STR "\x00"
     "\x00\x00\x00\x2b" "\x00\x14"
    MSG_HELP_UNDO_STR ""
     "\x00\x00\x00\x2c" "\x00\x10"
    MSG_HELP_REDO_STR "\x00"
     "\x00\x00\x00\x2d" "\x00\x18"
    MSG_HELP_CUT_STR "\x00"
     "\x00\x00\x00\x2e" "\x00\x14"
    MSG_HELP_COPY_STR ""
     "\x00\x00\x00\x2f" "\x00\x1a"
    MSG_HELP_PASTE_STR "\x00"
     "\x00\x00\x00\x30" "\x00\x10"
    MSG_HELP_FIND_STR ""
     "\x00\x00\x00\x31" "\x00\x14"
    MSG_HELP_BUILD_STR "\x00"
     "\x00\x00\x00\x32" "\x00\x1c"
    MSG_HELP_RUN_STR "\x00"
     "\x00\x00\x00\x33" "\x00\x14"
    MSG_HELP_COMMANDS_STR ""
     "\x00\x00\x00\x34" "\x00\x0c"
    MSG_UNTITLED_STR ""
     "\x00\x00\x00\x35" "\x00\x04"
    MSG_LIST_FILE_STR ""
     "\x00\x00\x00\x36" "\x00\x04"
    MSG_LIST_LINE_STR ""
     "\x00\x00\x00\x37" "\x00\x08"
    MSG_LIST_MESSAGE_STR "\x00"
     "\x00\x00\x00\x38" "\x00\x2e"
    MSG_LIST_HELP_STR "\x00"
     "\x00\x00\x00\x39" "\x00\x06"
    MSG_STATUS_READY_STR ""
     "\x00\x00\x00\x3a" "\x00\x14"
    MSG_STATUS_POSITION_STR ""
     "\x00\x00\x00\x3b" "\x00\x0a"
    MSG_STATUS_LOADED_STR ""
     "\x00\x00\x00\x3c" "\x00\x26"
    MSG_STATUS_DETOKENISED_STR "\x00"
     "\x00\x00\x00\x3d" "\x00\x0a"
    MSG_STATUS_SAVED_STR "\x00"
     "\x00\x00\x00\x3e" "\x00\x10"
    MSG_STATUS_COMPILING_STR "\x00"
     "\x00\x00\x00\x3f" "\x00\x10"
    MSG_STATUS_CONVERTING_STR ""
     "\x00\x00\x00\x40" "\x00\x0c"
    MSG_STATUS_COMPILED_STR "\x00"
     "\x00\x00\x00\x41" "\x00\x1e"
    MSG_STATUS_COMPILED_MESSAGES_STR "\x00"
     "\x00\x00\x00\x42" "\x00\x0c"
    MSG_STATUS_STARTED_STR "\x00"
     "\x00\x00\x00\x43" "\x00\x20"
    MSG_STATUS_FAILED_STR "\x00"
     "\x00\x00\x00\x44" "\x00\x14"
    MSG_STATUS_CONVERTED_STR ""
     "\x00\x00\x00\x45" "\x00\x1e"
    MSG_STATUS_BUSY_STR ""
     "\x00\x00\x00\x46" "\x00\x0e"
    MSG_STATUS_NOTFOUND_STR "\x00"
     "\x00\x00\x00\x47" "\x00\x14"
    MSG_STATUS_REPLACED_STR "\x00"
     "\x00\x00\x00\x48" "\x00\x12"
    MSG_STATUS_PREFS_SAVED_STR ""
     "\x00\x00\x00\x49" "\x00\x12"
    MSG_ASL_OPEN_STR "\x00"
     "\x00\x00\x00\x4a" "\x00\x14"
    MSG_ASL_SAVE_STR ""
     "\x00\x00\x00\x4b" "\x00\x10"
    MSG_ASL_FD_STR "\x00"
     "\x00\x00\x00\x4c" "\x00\x10"
    MSG_ASL_PREFS_LOAD_STR ""
     "\x00\x00\x00\x4d" "\x00\x14"
    MSG_ASL_PREFS_SAVE_STR "\x00"
     "\x00\x00\x00\x4e" "\x00\x04"
    MSG_REQ_OK_STR ""
     "\x00\x00\x00\x4f" "\x00\x22"
    MSG_REQ_UNSAVED_STR "\x00"
     "\x00\x00\x00\x50" "\x00\x1c"
    MSG_REQ_UNSAVED_GADS_STR "\x00"
     "\x00\x00\x00\x51" "\x00\x10"
    MSG_REQ_QUIT_STR "\x00"
     "\x00\x00\x00\x52" "\x00\x0e"
    MSG_REQ_QUIT_GADS_STR ""
     "\x00\x00\x00\x53" "\x00\x2e"
    MSG_REQ_QUIT_UNSAVED_STR ""
     "\x00\x00\x00\x54" "\x00\x28"
    MSG_REQ_QUIT_UNSAVED_GADS_STR "\x00"
     "\x00\x00\x00\x55" "\x00\x22"
    MSG_REQ_OVERWRITE_STR ""
     "\x00\x00\x00\x56" "\x00\x12"
    MSG_REQ_OVERWRITE_GADS_STR "\x00"
     "\x00\x00\x00\x57" "\x00\x36"
    MSG_REQ_SAVEFIRST_STR ""
     "\x00\x00\x00\x58" "\x00\x26"
    MSG_REQ_NOPROGRAM_STR "\x00"
     "\x00\x00\x00\x59" "\x00\x5a"
    MSG_REQ_NO68000FPU_STR "\x00"
     "\x00\x00\x00\x5a" "\x00\x2a"
    MSG_REQ_NOMANUAL_STR "\x00"
     "\x00\x00\x00\x5b" "\x00\x0e"
    MSG_REQ_NOCOMMANDS_STR ""
     "\x00\x00\x00\x5c" "\x00\xf6"
    MSG_REQ_ABOUT_STR "\x00"
     "\x00\x00\x00\x5d" "\x00\x10"
    MSG_ERR_READ_STR "\x00"
     "\x00\x00\x00\x5e" "\x00\x10"
    MSG_ERR_WRITE_STR ""
     "\x00\x00\x00\x5f" "\x00\x1a"
    MSG_ERR_DAMAGED_STR "\x00"
     "\x00\x00\x00\x60" "\x00\x12"
    MSG_ERR_MEMORY_STR ""
     "\x00\x00\x00\x61" "\x00\x10"
    MSG_ERR_START_STR ""
     "\x00\x00\x00\x62" "\x00\x10"
    MSG_FIND_TITLE_STR ""
     "\x00\x00\x00\x63" "\x00\x06"
    MSG_FIND_TEXT_STR "\x00"
     "\x00\x00\x00\x64" "\x00\x0e"
    MSG_FIND_REPLACE_STR "\x00"
     "\x00\x00\x00\x65" "\x00\x1c"
    MSG_FIND_CASE_STR "\x00"
     "\x00\x00\x00\x66" "\x00\x0a"
    MSG_FIND_NEXT_STR ""
     "\x00\x00\x00\x67" "\x00\x08"
    MSG_FIND_REPLACE_ONE_STR ""
     "\x00\x00\x00\x68" "\x00\x0c"
    MSG_FIND_REPLACE_ALL_STR ""
     "\x00\x00\x00\x69" "\x00\x0c"
    MSG_PREFS_TITLE_STR "\x00"
     "\x00\x00\x00\x6a" "\x00\x16"
    MSG_PREFS_AUTHOR_STR ""
     "\x00\x00\x00\x6b" "\x00\x06"
    MSG_PREFS_NAME_STR "\x00"
     "\x00\x00\x00\x6c" "\x00\x08"
    MSG_PREFS_COMPANY_STR ""
     "\x00\x00\x00\x6d" "\x00\x08"
    MSG_PREFS_EMAIL_STR "\x00"
     "\x00\x00\x00\x6e" "\x00\x08"
    MSG_PREFS_COMPILER_STR ""
     "\x00\x00\x00\x6f" "\x00\x0a"
    MSG_PREFS_CPU_STR ""
     "\x00\x00\x00\x70" "\x00\x08"
    MSG_PREFS_FPU_STR ""
     "\x00\x00\x00\x71" "\x00\x0e"
    MSG_PREFS_OPTIMISE_STR "\x00"
     "\x00\x00\x00\x72" "\x00\x04"
    MSG_PREFS_OPT0_STR ""
     "\x00\x00\x00\x73" "\x00\x06"
    MSG_PREFS_OPT1_STR ""
     "\x00\x00\x00\x74" "\x00\x06"
    MSG_PREFS_OPT2_STR ""
     "\x00\x00\x00\x75" "\x00\x0a"
    MSG_PREFS_DIALECT_STR "\x00"
     "\x00\x00\x00\x76" "\x00\x16"
    MSG_PREFS_DIALECT_AUTO_STR ""
     "\x00\x00\x00\x77" "\x00\x06"
    MSG_PREFS_FILES_STR "\x00"
     "\x00\x00\x00\x78" "\x00\x0a"
    MSG_PREFS_PATH_STR "\x00"
     "\x00\x00\x00\x79" "\x00\x06"
    MSG_PREFS_SAVE_STR "\x00"
     "\x00\x00\x00\x7a" "\x00\x04"
    MSG_PREFS_USE_STR ""
     "\x00\x00\x00\x7b" "\x00\x08"
    MSG_PREFS_CANCEL_STR "\x00"
     "\x00\x00\x00\x7c" "\x00\x08"
    MSG_COMMANDS_TITLE_STR ""
     "\x00\x00\x00\x7d" "\x00\x06"
    MSG_COMMANDS_FILTER_STR "\x00"
     "\x00\x00\x00\x7e" "\x00\x34"
    MSG_COMMANDS_HINT_STR "\x00"
     "\x00\x00\x00\x7f" "\x00\x16"
    MSG_COMMANDS_FILE_STR "\x00"
     "\x00\x00\x00\x80" "\x00\x08"
    MSG_DEBUG_TITLE_STR ""
     "\x00\x00\x00\x81" "\x00\x16"
    MSG_DEBUG_IDLE_STR ""
     "\x00\x00\x00\x82" "\x00\x18"
    MSG_DEBUG_RUNNING_STR "\x00"
     "\x00\x00\x00\x83" "\x00\x16"
    MSG_DEBUG_ENDED_STR ""
     "\x00\x00\x00\x84" "\x00\x10"
    MSG_DEBUG_AT_STR ""
     "\x00\x00\x00\x85" "\x00\x1e"
    MSG_DEBUG_BREAKPOINT_STR ""
     "\x00\x00\x00\x86" "\x00\x1a"
    MSG_DEBUG_PAUSED_STR ""
     "\x00\x00\x00\x87" "\x00\x18"
    MSG_DEBUG_STOP_STR ""
     "\x00\x00\x00\x88" "\x00\x1c"
    MSG_DEBUG_ERROR_STR "\x00"
     "\x00\x00\x00\x89" "\x00\x3c"
    MSG_DEBUG_WINDOW_STR "\x00"
     "\x00\x00\x00\x8a" "\x00\x04"
    MSG_DEBUG_GO_STR ""
     "\x00\x00\x00\x8b" "\x00\x06"
    MSG_DEBUG_STEP_STR "\x00"
     "\x00\x00\x00\x8c" "\x00\x0a"
    MSG_DEBUG_OVER_STR ""
     "\x00\x00\x00\x8d" "\x00\x0a"
    MSG_DEBUG_OUT_STR "\x00"
     "\x00\x00\x00\x8e" "\x00\x06"
    MSG_DEBUG_PAUSE_STR ""
     "\x00\x00\x00\x8f" "\x00\x04"
    MSG_DEBUG_END_STR ""
     "\x00\x00\x00\x90" "\x00\x12"
    MSG_DEBUG_FOLLOW_STR "\x00"
     "\x00\x00\x00\x91" "\x00\x04"
    MSG_DEBUG_SUB_STR "\x00"
     "\x00\x00\x00\x92" "\x00\x08"
    MSG_DEBUG_VARIABLE_STR ""
     "\x00\x00\x00\x93" "\x00\x06"
    MSG_DEBUG_VALUE_STR "\x00"
     "\x00\x00\x00\x94" "\x00\x0a"
    MSG_DEBUG_CALL_STR "\x00"
     "\x00\x00\x00\x95" "\x00\x0a"
    MSG_TEMPLATE_AUTHOR_STR ""
     "\x00\x00\x00\x96" "\x00\x0a"
    MSG_TEMPLATE_DATE_STR ""
     "\x00\x00\x00\x97" "\x00\x1c"
    MSG_TEMPLATE_TARGET_STR "\x00"
     "\x00\x00\x00\x98" "\x00\x08"
    MSG_E_NONE_STR ""
     "\x00\x00\x00\x99" "\x00\x0e"
    MSG_E_MEMORY_STR "\x00"
     "\x00\x00\x00\x9a" "\x00\x10"
    MSG_E_SYNTAX_STR "\x00"
     "\x00\x00\x00\x9b" "\x00\x16"
    MSG_E_EXPRESSION_STR ""
     "\x00\x00\x00\x9c" "\x00\x0a"
    MSG_E_EXPECTED_STR "\x00"
     "\x00\x00\x00\x9d" "\x00\x12"
    MSG_E_NO_END_STR ""
     "\x00\x00\x00\x9e" "\x00\x12"
    MSG_E_NO_START_STR ""
     "\x00\x00\x00\x9f" "\x00\x10"
    MSG_E_NESTING_STR "\x00"
     "\x00\x00\x00\xa0" "\x00\x0e"
    MSG_E_TYPE_STR ""
     "\x00\x00\x00\xa1" "\x00\x10"
    MSG_E_LABEL_UNKNOWN_STR ""
     "\x00\x00\x00\xa2" "\x00\x14"
    MSG_E_LABEL_TWICE_STR ""
     "\x00\x00\x00\xa3" "\x00\x0e"
    MSG_E_NAME_UNKNOWN_STR "\x00"
     "\x00\x00\x00\xa4" "\x00\x14"
    MSG_E_NAME_TWICE_STR "\x00"
     "\x00\x00\x00\xa5" "\x00\x1a"
    MSG_E_ARGUMENTS_STR ""
     "\x00\x00\x00\xa6" "\x00\x1c"
    MSG_E_NOT_CALLABLE_STR ""
     "\x00\x00\x00\xa7" "\x00\x0e"
    MSG_E_TYPE_UNKNOWN_STR "\x00"
     "\x00\x00\x00\xa8" "\x00\x0c"
    MSG_E_NOT_A_CLASS_STR ""
     "\x00\x00\x00\xa9" "\x00\x1e"
    MSG_E_COMBINATION_STR "\x00"
     "\x00\x00\x00\xaa" "\x00\x1a"
    MSG_MENU_QBASIC_STR "\x00"
     "\x00\x00\x00\xab" "\x00\x16"
    MSG_ASL_QBASIC_STR ""
     "\x00\x00\x00\xac" "\x00\x2e"
    MSG_STATUS_QBASIC_STR "\x00"
     "\x00\x00\x00\xad" "\x00\x36"
    MSG_ERR_QBINARY_STR "\x00"
     "\x00\x00\x00\xae" "\x00\x34"
    MSG_Q_RENAMED_STR "\x00"
     "\x00\x00\x00\xaf" "\x00\x30"
    MSG_Q_LEFT_OUT_STR "\x00"
     "\x00\x00\x00\xb0" "\x00\x32"
    MSG_Q_ZERO_STR "\x00"
     "\x00\x00\x00\xb1" "\x00\x20"
    MSG_Q_MISSING_STR ""
     "\x00\x00\x00\xb2" "\x00\x50"
    MSG_Q_DELAY_STR ""
     "\x00\x00\x00\xb3" "\x00\x32"
    MSG_Q_INCLUDE_STR "\x00"
     "\x00\x00\x00\xb4" "\x00\x06"
    MSG_PREFS_EDITOR_STR ""
     "\x00\x00\x00\xb5" "\x00\x0a"
    MSG_PREFS_KEYWORDS_STR "\x00"
     "\x00\x00\x00\xb6" "\x00\x06"
    MSG_PREFS_TEXTS_STR ""
     "\x00\x00\x00\xb7" "\x00\x08"
    MSG_PREFS_NUMBERS_STR ""
     "\x00\x00\x00\xb8" "\x00\x0a"
    MSG_PREFS_COMMENTS_STR "\x00"
     "\x00\x00\x00\xb9" "\x00\x36"
    MSG_PREFS_HOVER_STR ""
     "\x00\x00\x00\xba" "\x00\x10"
    MSG_PREFS_FACTORY_STR ""
     "\x00\x00\x00\xbb" "\x00\x0c"
    MSG_NEW_TITLE_STR "\x00"
     "\x00\x00\x00\xbc" "\x00\x08"
    MSG_NEW_LANGUAGE_STR ""
     "\x00\x00\x00\xbd" "\x00\x06"
    MSG_NEW_SYSTEM_STR ""
     "\x00\x00\x00\xbe" "\x00\x08"
    MSG_NEW_OK_STR "\x00"
     "\x00\x00\x00\xbf" "\x00\x10"
    MSG_E_NO_NAME_STR ""
     "\x00\x00\x00\xc0" "\x00\x14"
    MSG_E_NO_VARIABLE_STR ""
     "\x00\x00\x00\xc1" "\x00\x12"
    MSG_E_NO_ARRAY_STR "\x00"
     "\x00\x00\x00\xc2" "\x00\x12"
    MSG_E_NO_LABEL_STR "\x00"
     "\x00\x00\x00\xc3" "\x00\x12"
    MSG_E_NO_LETTER_STR ""
     "\x00\x00\x00\xc4" "\x00\x1c"
    MSG_E_RECORDS_STR "\x00"
     "\x00\x00\x00\xc5" "\x00\x0e"
    MSG_E_MACHINE_STR "\x00"
     "\x00\x00\x00\xc6" "\x00\x14"
    MSG_LINE_END_STR "\x00"
     "\x00\x00\x00\xc7" "\x00\x0e"
    MSG_TEXT_EXPECTED_STR "\x00"
     "\x00\x00\x00\xc8" "\x00\x10"
    MSG_NUMBER_EXPECTED_STR "\x00"
     "\x00\x00\x00\xc9" "\x00\x10"
    MSG_INTEGER_EXPECTED_STR ""
     "\x00\x00\x00\xca" "\x00\x0e"
    MSG_LONG_EXPECTED_STR "\x00"
     "\x00\x00\x00\xcb" "\x00\x10"
    MSG_SINGLE_EXPECTED_STR "\x00"
     "\x00\x00\x00\xcc" "\x00\x10"
    MSG_DOUBLE_EXPECTED_STR "\x00"
     "\x00\x00\x00\xcd" "\x00\x06"
    MSG_ZERO_OR_ONE_STR ""
     "\x00\x00\x00\xce" "\x00\x40"
    MSG_PREFS_CAPITALS_STR "\x00"
     "\x00\x00\x00\xcf" "\x00\x0e"
    MSG_MENU_GOTO_STR "\x00"
     "\x00\x00\x00\xd0" "\x00\x0a"
    MSG_GOTO_TITLE_STR ""
     "\x00\x00\x00\xd1" "\x00\x10"
    MSG_GOTO_LINE_STR ""
     "\x00\x00\x00\xd2" "\x00\x04"
    MSG_GOTO_OK_STR "\x00"
     "\x00\x00\x00\xd3" "\x00\x04"
    MSG_COMMANDS_OK_STR "\x00"
     "\x00\x00\x00\xd4" "\x00\x16"
    MSG_GUI_TITLE_STR "\x00"
     "\x00\x00\x00\xd5" "\x00\x04"
    MSG_GUI_NEW_STR ""
     "\x00\x00\x00\xd6" "\x00\x08"
    MSG_GUI_OPEN_STR ""
     "\x00\x00\x00\xd7" "\x00\x06"
    MSG_GUI_SAVE_STR "\x00"
     "\x00\x00\x00\xd8" "\x00\x0c"
    MSG_GUI_SAVEAS_STR "\x00"
     "\x00\x00\x00\xd9" "\x00\x06"
    MSG_GUI_UNDO_STR "\x00"
     "\x00\x00\x00\xda" "\x00\x08"
    MSG_GUI_PREVIEW_STR ""
     "\x00\x00\x00\xdb" "\x00\x08"
    MSG_GUI_PROGRAM_STR ""
     "\x00\x00\x00\xdc" "\x00\x06"
    MSG_GUI_INSERT_STR ""
     "\x00\x00\x00\xdd" "\x00\x08"
    MSG_GUI_OBJECTS_STR "\x00"
     "\x00\x00\x00\xde" "\x00\x0a"
    MSG_GUI_PROPERTIES_STR ""
     "\x00\x00\x00\xdf" "\x00\x02"
    MSG_GUI_UP_STR ""
     "\x00\x00\x00\xe0" "\x00\x04"
    MSG_GUI_DOWN_STR ""
     "\x00\x00\x00\xe1" "\x00\x06"
    MSG_GUI_TWICE_STR ""
     "\x00\x00\x00\xe2" "\x00\x06"
    MSG_GUI_DELETE_STR ""
     "\x00\x00\x00\xe3" "\x00\x04"
    MSG_GUI_NAME_STR ""
     "\x00\x00\x00\xe4" "\x00\x08"
    MSG_GUI_UNTITLED_STR ""
     "\x00\x00\x00\xe5" "\x00\x0c"
    MSG_GUI_ENTRIES_STR ""
     "\x00\x00\x00\xe6" "\x00\x14"
    MSG_GUI_ASL_OPEN_STR "\x00"
     "\x00\x00\x00\xe7" "\x00\x16"
    MSG_GUI_ASL_SAVE_STR ""
     "\x00\x00\x00\xe8" "\x00\x8e"
    MSG_GUI_HINT_EVENT_STR ""
     "\x00\x00\x00\xe9" "\x00\x34"
    MSG_GUI_HINT_ENTRIES_STR "\x00"
     "\x00\x00\x00\xea" "\x00\x2e"
    MSG_GUI_READY_STR ""
     "\x00\x00\x00\xeb" "\x00\x1e"
    MSG_GUI_NO_PLACE_STR ""
     "\x00\x00\x00\xec" "\x00\x1c"
    MSG_GUI_NO_PREVIEW_STR ""
     "\x00\x00\x00\xed" "\x00\x2e"
    MSG_GUI_BAD_FILE_STR "\x00"
     "\x00\x00\x00\xee" "\x00\x0a"
    MSG_GUI_BAD_STR "\x00"
     "\x00\x00\x00\xef" "\x00\x26"
    MSG_GUI_MADE_STR "\x00"
     "\x00\x00\x00\xf0" "\x00\x0c"
    MSG_GUI_SAVED_STR ""
     "\x00\x00\x00\xf1" "\x00\x0c"
    MSG_GUIK_APPLICATION_STR "\x00"
     "\x00\x00\x00\xf2" "\x00\x06"
    MSG_GUIK_WINDOW_STR ""
     "\x00\x00\x00\xf3" "\x00\x06"
    MSG_GUIK_GROUP_STR "\x00"
     "\x00\x00\x00\xf4" "\x00\x08"
    MSG_GUIK_REGISTER_STR ""
     "\x00\x00\x00\xf5" "\x00\x06"
    MSG_GUIK_LABEL_STR "\x00"
     "\x00\x00\x00\xf6" "\x00\x04"
    MSG_GUIK_TEXT_STR ""
     "\x00\x00\x00\xf7" "\x00\x06"
    MSG_GUIK_BUTTON_STR ""
     "\x00\x00\x00\xf8" "\x00\x06"
    MSG_GUIK_STRING_STR ""
     "\x00\x00\x00\xf9" "\x00\x0a"
    MSG_GUIK_CHECK_STR "\x00"
     "\x00\x00\x00\xfa" "\x00\x06"
    MSG_GUIK_CYCLE_STR "\x00"
     "\x00\x00\x00\xfb" "\x00\x0e"
    MSG_GUIK_RADIO_STR "\x00"
     "\x00\x00\x00\xfc" "\x00\x06"
    MSG_GUIK_SLIDER_STR ""
     "\x00\x00\x00\xfd" "\x00\x06"
    MSG_GUIK_GAUGE_STR "\x00"
     "\x00\x00\x00\xfe" "\x00\x04"
    MSG_GUIK_LIST_STR ""
     "\x00\x00\x00\xff" "\x00\x06"
    MSG_GUIK_SPACE_STR "\x00"
     "\x00\x00\x01\x00" "\x00\x04"
    MSG_GUIK_LINE_STR ""
     "\x00\x00\x01\x01" "\x00\x06"
    MSG_GUIK_MENUS_STR "\x00"
     "\x00\x00\x01\x02" "\x00\x04"
    MSG_GUIK_MENU_STR ""
     "\x00\x00\x01\x03" "\x00\x0a"
    MSG_GUIK_ITEM_STR "\x00"
     "\x00\x00\x01\x04" "\x00\x0a"
    MSG_GUIK_SEPARATOR_STR "\x00"
     "\x00\x00\x01\x05" "\x00\x06"
    MSG_GUIP_TITLE_STR "\x00"
     "\x00\x00\x01\x06" "\x00\x08"
    MSG_GUIP_VERSION_STR "\x00"
     "\x00\x00\x01\x07" "\x00\x06"
    MSG_GUIP_AUTHOR_STR ""
     "\x00\x00\x01\x08" "\x00\x0a"
    MSG_GUIP_COPYRIGHT_STR "\x00"
     "\x00\x00\x01\x09" "\x00\x0c"
    MSG_GUIP_DESCRIPTION_STR "\x00"
     "\x00\x00\x01\x0a" "\x00\x0e"
    MSG_GUIP_BASE_STR ""
     "\x00\x00\x01\x0b" "\x00\x0a"
    MSG_GUIP_DIRECTION_STR "\x00"
     "\x00\x00\x01\x0c" "\x00\x12"
    MSG_GUIP_OPEN_STR "\x00"
     "\x00\x00\x01\x0d" "\x00\x0c"
    MSG_GUIP_ONCLOSE_STR "\x00"
     "\x00\x00\x01\x0e" "\x00\x10"
    MSG_GUIP_ID_STR ""
     "\x00\x00\x01\x0f" "\x00\x08"
    MSG_GUIP_COLUMNS_STR "\x00"
     "\x00\x00\x01\x10" "\x00\x06"
    MSG_GUIP_FRAME_STR "\x00"
     "\x00\x00\x01\x11" "\x00\x0a"
    MSG_GUIP_SAMESIZE_STR "\x00"
     "\x00\x00\x01\x12" "\x00\x0e"
    MSG_GUIP_SPACING_STR "\x00"
     "\x00\x00\x01\x13" "\x00\x06"
    MSG_GUIP_TITLES_STR ""
     "\x00\x00\x01\x14" "\x00\x04"
    MSG_GUIP_TEXT_STR ""
     "\x00\x00\x01\x15" "\x00\x0a"
    MSG_GUIP_ALIGN_STR "\x00"
     "\x00\x00\x01\x16" "\x00\x0c"
    MSG_GUIP_ONCLICK_STR ""
     "\x00\x00\x01\x17" "\x00\x0c"
    MSG_GUIP_MAXLEN_STR ""
     "\x00\x00\x01\x18" "\x00\x12"
    MSG_GUIP_ACCEPT_STR ""
     "\x00\x00\x01\x19" "\x00\x06"
    MSG_GUIP_SECRET_STR ""
     "\x00\x00\x01\x1a" "\x00\x0a"
    MSG_GUIP_ONENTER_STR "\x00"
     "\x00\x00\x01\x1b" "\x00\x08"
    MSG_GUIP_CHECKED_STR "\x00"
     "\x00\x00\x01\x1c" "\x00\x0c"
    MSG_GUIP_ONCHANGE_STR ""
     "\x00\x00\x01\x1d" "\x00\x08"
    MSG_GUIP_ENTRIES_STR "\x00"
     "\x00\x00\x01\x1e" "\x00\x0c"
    MSG_GUIP_ACTIVE_STR ""
     "\x00\x00\x01\x1f" "\x00\x0e"
    MSG_GUIP_MIN_STR ""
     "\x00\x00\x01\x20" "\x00\x0e"
    MSG_GUIP_MAX_STR ""
     "\x00\x00\x01\x21" "\x00\x06"
    MSG_GUIP_VALUE_STR "\x00"
     "\x00\x00\x01\x22" "\x00\x0c"
    MSG_GUIP_ONSELECT_STR "\x00"
     "\x00\x00\x01\x23" "\x00\x12"
    MSG_GUIP_ONDOUBLECLICK_STR "\x00"
     "\x00\x00\x01\x24" "\x00\x08"
    MSG_GUIP_KEY_STR ""
     "\x00\x00\x01\x25" "\x00\x0e"
    MSG_GUIP_CHECKABLE_STR ""
     "\x00\x00\x01\x26" "\x00\x08"
    MSG_GUIP_DISABLED_STR ""
     "\x00\x00\x01\x27" "\x00\x0c"
    MSG_GUIP_ONCHOOSE_STR "\x00"
     "\x00\x00\x01\x28" "\x00\x0c"
    MSG_GUIP_HELP_STR "\x00"
     "\x00\x00\x01\x29" "\x00\x06"
    MSG_GUIP_WEIGHT_STR ""
     "\x00\x00\x01\x2a" "\x00\x10"
    MSG_GUIP_WIDTH_STR "\x00"
     "\x00\x00\x01\x2b" "\x00\x10"
    MSG_GUIP_HEIGHT_STR ""
     "\x00\x00\x01\x2c" "\x00\x08"
    MSG_GUIC_VERTICAL_STR ""
     "\x00\x00\x01\x2d" "\x00\x0a"
    MSG_GUIC_HORIZONTAL_STR ""
     "\x00\x00\x01\x2e" "\x00\x04"
    MSG_GUIC_LEFT_STR ""
     "\x00\x00\x01\x2f" "\x00\x06"
    MSG_GUIC_CENTER_STR ""
     "\x00\x00\x01\x30" "\x00\x06"
    MSG_GUIC_RIGHT_STR "\x00"
     "\x00\x00\x01\x31" "\x00\x10"
    MSG_GUIW_NAME_STR "\x00"
     "\x00\x00\x01\x32" "\x00\x1c"
    MSG_GUIW_KEYWORD_STR "\x00"
     "\x00\x00\x01\x33" "\x00\x1a"
    MSG_GUIW_TWICE_STR "\x00"
     "\x00\x00\x01\x34" "\x00\x12"
    MSG_GUIW_WINDOW_STR ""
     "\x00\x00\x01\x35" "\x00\x18"
    MSG_GUIW_EVENT_STR "\x00"
     "\x00\x00\x01\x36" "\x00\x12"
    MSG_GUIW_NUMBER_STR "\x00"
     "\x00\x00\x01\x37" "\x00\x28"
    MSG_GUIW_RESERVED_STR ""
     "\x00\x00\x01\x38" "\x00\xa4"
    MSG_REQ_INTHEWAY_STR ""
     "\x00\x00\x01\x39" "\x00\x18"
    MSG_REQ_INTHEWAY_GADS_STR ""
     "\x00\x00\x01\x3a" "\x00\x10"
    MSG_ASL_PROGRAM_STR "\x00"
     "\x00\x00\x01\x3b" "\x00\x0e"
    MSG_GUI_WRAP_STR ""
     "\x00\x00\x01\x3c" "\x00\x0c"
    MSG_GUI_UNWRAP_STR ""
     "\x00\x00\x01\x3d" "\x00\x3a"
    MSG_GUI_WRAPPED_STR ""
     "\x00\x00\x01\x3e" "\x00\x2c"
    MSG_GUI_UNWRAPPED_STR ""
     "\x00\x00\x01\x3f" "\x00\x48"
    MSG_GUI_NO_WRAP_STR ""
     "\x00\x00\x01\x40" "\x00\x2e"
    MSG_GUI_NO_UNWRAP_STR "\x00"
     "\x00\x00\x01\x41" "\x00\x44"
    MSG_GUI_NO_PAGE_STR "\x00"
     "\x00\x00\x01\x42" "\x00\x38"
    MSG_GUI_NO_UP_STR "\x00"
     "\x00\x00\x01\x43" "\x00\x3a"
    MSG_GUI_NO_DOWN_STR ""
     "\x00\x00\x01\x44" "\x00\x4c"
    MSG_GUI_NO_DROP_STR ""
     "\x00\x00\x01\x45" "\x00\x2a"
    MSG_GUI_NO_WINDOW_STR "\x00"
     "\x00\x00\x01\x46" "\x00\x2e"
    MSG_GUI_ONLY_ONE_STR ""
     "\x00\x00\x01\x47" "\x00\x5e"
    MSG_GUI_HINT_TREE_STR ""
     "\x00\x00\x01\x48" "\x00\x1c"
    MSG_MANUAL_FILE_STR ""

};

#endif /* MUIBasic5_BLOCK */


/****************************************************************************/


#ifdef MUIBasic5_CODE

#ifndef MUIBasic5_CODE_EXISTS
 #define MUIBasic5_CODE_EXISTS

 STRPTR GetMUIBasic5String(struct MUIBasic5_LocaleInfo *li, LONG stringNum)
 {
 LONG   *l;
 UWORD  *w;
 STRPTR  builtIn;

     l = (LONG *)MUIBasic5_Block;

     while (*l != stringNum)
       {
       w = (UWORD *)((ULONG)l + 4);
       l = (LONG *)((ULONG)l + (ULONG)*w + 6);
       }
     builtIn = (STRPTR)((ULONG)l + 6);

// #define MUIBasic5_XLocaleBase LocaleBase
// #define LocaleBase li->li_LocaleBase
    
     if(LocaleBase && li)
        return(GetCatalogStr(li->li_Catalog, stringNum, builtIn));

// #undef  LocaleBase
// #define LocaleBase XLocaleBase
// #undef  MUIBasic5_XLocaleBase

     return(builtIn);
 }

#else

 STRPTR GetMUIBasic5String(struct MUIBasic5_LocaleInfo *li, LONG stringNum);

#endif /* MUIBasic5_CODE_EXISTS */

#endif /* MUIBasic5_CODE */


/****************************************************************************/


#endif /* MUIBasic5_STRINGS_H */
