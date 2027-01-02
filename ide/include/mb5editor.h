/*
 * MUIBasic5 - source editor: MB5Editor (subclass of TextEditor.mcc) and
 * MB5LineNumbers (the column left of it).
 *
 *   slider = ScrollbarObject, End;
 *   editor = MB5EditorObject, MUIA_TextEditor_Slider, slider, End;
 *   column = MB5LineNumbersObject, MUIA_MB5LineNumbers_Editor, editor,
 *                                  MUIA_MB5LineNumbers_Slider, slider, End;
 *
 * A click into the column sets a breakpoint or takes it away. Breakpoints move
 * with their lines.
 *
 * The column must not get a frame: it would hide a part of the first number
 * if the text begins higher than the inside of that frame.
 */
#ifndef MB5EDITOR_H
#define MB5EDITOR_H

#include <exec/types.h>
#include <intuition/classusr.h>
#include <libraries/mui.h>
#include <mui/TextEditor_mcc.h>

#ifndef IPTR
#define IPTR ULONG
#endif

#define MB5_TAG(n) (TAG_USER | 0x4D420000 | (n))

/* MB5Editor */
#define MUIA_MB5Editor_Highlight     MB5_TAG(0x01) /* ISG BOOL, default TRUE */
#define MUIA_MB5Editor_Edits         MB5_TAG(0x02) /* ..G ULONG, text changes */
#define MUIA_MB5Editor_Blocks        MB5_TAG(0x03) /* ..G ULONG, SetBlock calls */
#define MUIA_MB5Editor_Lines         MB5_TAG(0x04) /* ..G LONG */
#define MUIA_MB5Editor_Pending       MB5_TAG(0x05) /* ..G BOOL, lines wait for colours */
#define MUIA_MB5Editor_Modified      MB5_TAG(0x06) /* .SG BOOL, TRUE after a change */
#define MUIA_MB5Editor_Dialect       MB5_TAG(0x07) /* ISG enum mb5_dialect, for the colours */
#define MUIA_MB5Editor_Current       MB5_TAG(0x08) /* .SG LONG, line of the debugger, 0 none */
#define MUIA_MB5Editor_Marks         MB5_TAG(0x09) /* ..G ULONG, other after a change of marks */
#define MUIA_MB5Editor_StopPen       MB5_TAG(0x0a) /* ..G LONG */
#define MUIA_MB5Editor_CurrentPen    MB5_TAG(0x0b) /* ..G LONG */
#define MUIA_MB5Editor_Colours       MB5_TAG(0x0c) /* .S. struct MUI_PenSpec[MB5_COLOURS] */
#define MUIA_MB5Editor_Hover         MB5_TAG(0x0d) /* .S. BOOL, look for the word below the mouse */
#define MUIA_MB5Editor_Word          MB5_TAG(0x0e) /* ..G char *, keyword below the mouse or "" */
#define MUIA_MB5Editor_Capitals      MB5_TAG(0x0f) /* .S. enum mb5_dialect: keywords in capitals
                                                      after RETURN; 0 leaves them */
#define MUIA_MB5Editor_WordHere      MB5_TAG(0x17) /* ..G char *, word at the start of the marked text,
                                                      otherwise at the cursor, or "" */
#define MUIM_MB5Editor_Look          MB5_TAG(0x16) /* private: timer */
#define MUIM_MB5Editor_SetText       MB5_TAG(0x10) /* load a whole program */
#define MUIM_MB5Editor_ColourLines   MB5_TAG(0x11) /* at once; returns wrong columns found */
#define MUIM_MB5Editor_GetText       MB5_TAG(0x13) /* without colours; FreeVec() it */
#define MUIM_MB5Editor_ToggleStop    MB5_TAG(0x14) /* breakpoint in this line, from 1 */
#define MUIM_MB5Editor_NextStop      MB5_TAG(0x15) /* the first one below this line, or 0 */
#define MUIM_MB5Editor_Tick          MB5_TAG(0x12) /* private: timer */

/* for MUIA_MB5Editor_Colours: keywords, texts and breakpoints, numbers, comments */
#define MB5_COLOURS 4
extern const ULONG mb5editor_rgb[MB5_COLOURS];     /* 0xRRGGBB, without settings */

struct MUIP_MB5Editor_SetText     { ULONG MethodID; CONST_STRPTR text; };
struct MUIP_MB5Editor_ToggleStop  { ULONG MethodID; LONG line; };
struct MUIP_MB5Editor_NextStop    { ULONG MethodID; LONG line; };
struct MUIP_MB5Editor_ColourLines { ULONG MethodID; LONG first; LONG last; };

/* MB5LineNumbers */
#define MUIA_MB5LineNumbers_Editor   MB5_TAG(0x20) /* I.. Object * */
#define MUIA_MB5LineNumbers_Slider   MB5_TAG(0x21) /* I.. Object * */
#define MUIM_MB5LineNumbers_Update   MB5_TAG(0x30)

extern struct MUI_CustomClass *MB5EditorClass, *MB5LineNumbersClass;

#define MB5EditorObject      (Object *)NewObject(MB5EditorClass->mcc_Class, NULL
#define MB5LineNumbersObject (Object *)NewObject(MB5LineNumbersClass->mcc_Class, NULL

BOOL mb5editor_init(void);   /* FALSE if TextEditor.mcc is missing */
void mb5editor_exit(void);   /* after the application object is gone */

#endif
