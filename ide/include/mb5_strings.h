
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
#define MSG_LINE_END 197
#define MSG_TEXT_EXPECTED 198
#define MSG_NUMBER_EXPECTED 199
#define MSG_INTEGER_EXPECTED 200
#define MSG_LONG_EXPECTED 201
#define MSG_SINGLE_EXPECTED 202
#define MSG_DOUBLE_EXPECTED 203
#define MSG_ZERO_OR_ONE 204
#define MSG_PREFS_CAPITALS 205
#define MSG_MENU_GOTO 206
#define MSG_GOTO_TITLE 207
#define MSG_GOTO_LINE 208
#define MSG_GOTO_OK 209
#define MSG_COMMANDS_OK 210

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
#define MSG_REQ_NOMANUAL_STR "The manual is not there yet."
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
     "\x00\x00\x00\x5a" "\x00\x1c"
    MSG_REQ_NOMANUAL_STR ""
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
     "\x00\x00\x00\xc5" "\x00\x14"
    MSG_LINE_END_STR "\x00"
     "\x00\x00\x00\xc6" "\x00\x0e"
    MSG_TEXT_EXPECTED_STR "\x00"
     "\x00\x00\x00\xc7" "\x00\x10"
    MSG_NUMBER_EXPECTED_STR "\x00"
     "\x00\x00\x00\xc8" "\x00\x10"
    MSG_INTEGER_EXPECTED_STR ""
     "\x00\x00\x00\xc9" "\x00\x0e"
    MSG_LONG_EXPECTED_STR "\x00"
     "\x00\x00\x00\xca" "\x00\x10"
    MSG_SINGLE_EXPECTED_STR "\x00"
     "\x00\x00\x00\xcb" "\x00\x10"
    MSG_DOUBLE_EXPECTED_STR "\x00"
     "\x00\x00\x00\xcc" "\x00\x06"
    MSG_ZERO_OR_ONE_STR ""
     "\x00\x00\x00\xcd" "\x00\x40"
    MSG_PREFS_CAPITALS_STR "\x00"
     "\x00\x00\x00\xce" "\x00\x0e"
    MSG_MENU_GOTO_STR "\x00"
     "\x00\x00\x00\xcf" "\x00\x0a"
    MSG_GOTO_TITLE_STR ""
     "\x00\x00\x00\xd0" "\x00\x10"
    MSG_GOTO_LINE_STR ""
     "\x00\x00\x00\xd1" "\x00\x04"
    MSG_GOTO_OK_STR "\x00"
     "\x00\x00\x00\xd2" "\x00\x04"
    MSG_COMMANDS_OK_STR "\x00"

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
