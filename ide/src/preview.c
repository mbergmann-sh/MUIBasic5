/*
 * MUIBasic5 - preview of the GUI builder: real MUI objects made from the model.
 * They are the same as those of the program, see core/src/mb5_guibas.c.
 */
#include <stdlib.h>
#include <string.h>
#include <libraries/gadtools.h>
#include "ide.h"
#include "mb5_gui.h"

static Object *shown;                            /* the window, or NULL */
static struct mb5_gui *model;                    /* a copy: MUI keeps pointers into it */
static APTR pool;

#define TAG(a, v) (t->ti_Tag = (a), t->ti_Data = (IPTR)(v), t++)

static long number(const struct mb5_gui *g, const char *name) { return mb5_gui_number(g, name); }
static const char *text(const struct mb5_gui *g, const char *name) { return mb5_gui_get(g, name); }

static BOOL is(const struct mb5_gui *g, const char *name, const char *v)
{
    return !strcmp(text(g, name), v);
}

/* "one|two" as an array for MUI */
static char **split(const char *s)
{
    char **all, *copy, *p;
    LONG n = 2;

    if (!*s)
        s = "-";                                 /* MUI needs at least one */
    for (p = (char *)s; *p; p++)
        n += *p == '|';
    all = AllocPooled(pool, n * sizeof *all);
    copy = AllocPooled(pool, strlen(s) + 1);
    if (!all || !copy)
        return NULL;
    strcpy(copy, s);
    n = 0;
    all[n++] = copy;
    for (p = copy; *p; p++)
        if (*p == '|') {
            *p = '\0';
            all[n++] = p + 1;
        }
    all[n] = NULL;
    return all;
}

static struct TagItem *button(struct TagItem *t, const struct mb5_gui *g)
{
    const char *s;
    char *plain = AllocPooled(pool, strlen(text(g, "Text")) + 1);
    LONG n = 0, key = 0;

    TAG(MUIA_Frame, MUIV_Frame_Button);
    TAG(MUIA_Font, MUIV_Font_Button);
    TAG(MUIA_Background, MUII_ButtonBack);
    TAG(MUIA_InputMode, MUIV_InputMode_RelVerify);
    if (!plain)
        return t;
    for (s = text(g, "Text"); *s; s++)
        if (*s == '_' && s[1] && !key)
            key = (UBYTE)s[1];
        else
            plain[n++] = *s;
    plain[n] = '\0';
    TAG(MUIA_Text_Contents, plain);
    TAG(MUIA_Text_PreParse, "\033c");
    if (key)
        TAG(MUIA_Text_HiChar, key);
    return t;
}

static Object *list(const struct mb5_gui *g)
{
    Object *o = ListObject,
        InputListFrame,
        MUIA_List_ConstructHook, MUIV_List_ConstructHook_String,
        MUIA_List_DestructHook, MUIV_List_DestructHook_String,
    End;
    char **entries = *text(g, "Entries") ? split(text(g, "Entries")) : NULL;

    if (o && entries)
        DoMethod(o, MUIM_List_Insert, (IPTR)entries, -1, MUIV_List_Insert_Bottom);
    return o;
}

static Object *make(const struct mb5_gui *g)
{
    const struct mb5_gui *c;
    struct TagItem *t, *tags;
    const char *class = MUIC_Rectangle;
    LONG n = 24;

    if (g->kind == MB5_GUI_LABEL)
        return MUI_MakeObject(MUIO_Label, (IPTR)text(g, "Text"), MUIO_Label_DoubleFrame);
    for (c = g->child; c; c = c->next)
        n++;
    t = tags = AllocPooled(pool, n * sizeof *t);
    if (!tags)
        return NULL;
    switch (g->kind) {
    case MB5_GUI_WINDOW: case MB5_GUI_GROUP:
        class = MUIC_Group;
        if (number(g, "Columns") > 1)
            TAG(MUIA_Group_Columns, number(g, "Columns"));
        else if (is(g, "Direction", "horizontal"))
            TAG(MUIA_Group_Horiz, TRUE);
        if (g->kind == MB5_GUI_WINDOW)
            break;
        if (number(g, "Frame") || *text(g, "Title"))
            TAG(MUIA_Frame, MUIV_Frame_Group);
        if (*text(g, "Title"))
            TAG(MUIA_FrameTitle, text(g, "Title"));
        if (number(g, "SameSize"))
            TAG(MUIA_Group_SameSize, TRUE);
        if (*text(g, "Spacing"))
            TAG(MUIA_Group_Spacing, number(g, "Spacing"));
        break;
    case MB5_GUI_REGISTER:
        class = MUIC_Register;
        TAG(MUIA_Register_Titles, split(text(g, "Titles")));
        TAG(MUIA_Register_Frame, TRUE);
        break;
    case MB5_GUI_MENUS:
        class = MUIC_Menustrip;
        break;
    case MB5_GUI_MENU:
        class = MUIC_Menu;
        TAG(MUIA_Menu_Title, text(g, "Title"));
        break;
    case MB5_GUI_SEPARATOR:
        class = MUIC_Menuitem;
        TAG(MUIA_Menuitem_Title, NM_BARLABEL);
        break;
    case MB5_GUI_ITEM:
        class = MUIC_Menuitem;
        TAG(MUIA_Menuitem_Title, text(g, "Title"));
        if (*text(g, "Key"))
            TAG(MUIA_Menuitem_Shortcut, text(g, "Key"));
        if (number(g, "Checkable")) {
            TAG(MUIA_Menuitem_Checkit, TRUE);
            TAG(MUIA_Menuitem_Toggle, TRUE);
            TAG(MUIA_Menuitem_Checked, number(g, "Checked"));
        }
        TAG(MUIA_Menuitem_Enabled, !number(g, "Disabled"));
        break;
    case MB5_GUI_TEXT:
        class = MUIC_Text;
        if (number(g, "Frame")) {
            TAG(MUIA_Frame, MUIV_Frame_Text);
            TAG(MUIA_Background, MUII_TextBack);
        }
        TAG(MUIA_Text_Contents, text(g, "Text"));
        TAG(MUIA_Text_PreParse, is(g, "Align", "center") ? "\033c"
                                : is(g, "Align", "right") ? "\033r" : "\033l");
        break;
    case MB5_GUI_BUTTON:
        class = MUIC_Text;
        t = button(t, g);
        break;
    case MB5_GUI_STRING:
        class = MUIC_String;
        TAG(MUIA_Frame, MUIV_Frame_String);
        TAG(MUIA_String_MaxLen, number(g, "MaxLen") + 1);
        TAG(MUIA_String_Contents, text(g, "Text"));
        if (*text(g, "Accept"))
            TAG(MUIA_String_Accept, text(g, "Accept"));
        if (number(g, "Secret"))
            TAG(MUIA_String_Secret, TRUE);
        break;
    case MB5_GUI_CHECK:
        class = MUIC_Image;
        TAG(MUIA_Frame, MUIV_Frame_ImageButton);
        TAG(MUIA_InputMode, MUIV_InputMode_Toggle);
        TAG(MUIA_Image_Spec, MUII_CheckMark);
        TAG(MUIA_Image_FreeVert, TRUE);
        TAG(MUIA_Background, MUII_ButtonBack);
        TAG(MUIA_ShowSelState, FALSE);
        TAG(MUIA_Selected, number(g, "Checked"));
        break;
    case MB5_GUI_CYCLE:
        class = MUIC_Cycle;
        TAG(MUIA_Cycle_Entries, split(text(g, "Entries")));
        TAG(MUIA_Cycle_Active, number(g, "Active"));
        break;
    case MB5_GUI_RADIO:
        class = MUIC_Radio;
        TAG(MUIA_Radio_Entries, split(text(g, "Entries")));
        TAG(MUIA_Radio_Active, number(g, "Active"));
        break;
    case MB5_GUI_SLIDER:
        class = MUIC_Slider;
        TAG(MUIA_Numeric_Min, number(g, "Min"));
        TAG(MUIA_Numeric_Max, number(g, "Max"));
        TAG(MUIA_Numeric_Value, number(g, "Value"));
        break;
    case MB5_GUI_GAUGE:
        class = MUIC_Gauge;
        TAG(MUIA_Frame, MUIV_Frame_Gauge);
        TAG(MUIA_Gauge_Horiz, TRUE);
        TAG(MUIA_Gauge_Max, number(g, "Max"));
        TAG(MUIA_Gauge_Current, number(g, "Value"));
        if (!*text(g, "Height"))
            TAG(MUIA_FixHeightTxt, "A");
        break;
    case MB5_GUI_LIST:
        class = MUIC_Listview;
        TAG(MUIA_Listview_List, list(g));
        break;
    case MB5_GUI_LINE:
        if (is(g, "Direction", "vertical")) {
            TAG(MUIA_Rectangle_VBar, TRUE);
            TAG(MUIA_FixWidth, 8);
        } else {
            TAG(MUIA_Rectangle_HBar, TRUE);
            TAG(MUIA_FixHeight, 8);
        }
        break;
    default:
        break;
    }
    if (g->kind >= MB5_GUI_GROUP && g->kind <= MB5_GUI_LINE) {
        if (*text(g, "Help"))
            TAG(MUIA_ShortHelp, text(g, "Help"));
        if (number(g, "Disabled"))
            TAG(MUIA_Disabled, TRUE);
        if (*text(g, "Weight"))
            TAG(MUIA_Weight, number(g, "Weight"));
        if (*text(g, "Width"))
            TAG(MUIA_FixWidth, number(g, "Width"));
        if (*text(g, "Height"))
            TAG(MUIA_FixHeight, number(g, "Height"));
    }
    for (c = g->child; c; c = c->next)
        if (c->kind != MB5_GUI_MENUS)
            TAG(g->kind >= MB5_GUI_MENUS ? MUIA_Family_Child : MUIA_Group_Child, make(c));
    TAG(TAG_DONE, 0);
    return MUI_NewObjectA((CONST_STRPTR)class, tags);
}

BOOL preview_is_open(void) { return shown != NULL; }

void preview_close(void)
{
    if (shown) {
        set(shown, MUIA_Window_Open, FALSE);
        DoMethod(app, OM_REMMEMBER, (IPTR)shown);
        MUI_DisposeObject(shown);
        shown = NULL;
    }
    if (pool)
        DeletePool(pool);
    pool = NULL;
    mb5_gui_free(model);
    model = NULL;
}

/* Where the one before it was. */
BOOL preview_open(const struct mb5_gui *w)
{
    LONG left = MUIV_Window_LeftEdge_Centered, top = MUIV_Window_TopEdge_Centered;
    const struct mb5_gui *c;
    Object *o, *strip = NULL;

    if (shown && value(shown, MUIA_Window_Open)) {
        left = value(shown, MUIA_Window_LeftEdge);
        top = value(shown, MUIA_Window_TopEdge);
    }
    preview_close();
    pool = CreatePool(MEMF_ANY | MEMF_CLEAR, 4096, 2048);
    model = mb5_gui_copy(w);
    if (!pool || !model) {
        preview_close();
        return FALSE;
    }
    o = make(model);
    for (c = model->child; c; c = c->next)
        if (c->kind == MB5_GUI_MENUS)
            strip = make(c);
    if (o)
        shown = WindowObject,
            MUIA_Window_Title, (Tag)text(model, "Title"),
            MUIA_Window_LeftEdge, left,
            MUIA_Window_TopEdge, top,
            MUIA_Window_Activate, FALSE,
            strip ? MUIA_Window_Menustrip : TAG_IGNORE, (Tag)strip,
            WindowContents, o,
        End;
    else if (strip)
        MUI_DisposeObject(strip);
    if (shown) {
        DoMethod(app, OM_ADDMEMBER, (IPTR)shown);
        DoMethod(shown, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
                 MUIV_Notify_Application, 2, MUIM_Application_ReturnID, ID_GUI_UNSHOW);
        set(shown, MUIA_Window_Open, TRUE);
        if (value(shown, MUIA_Window_Open))
            return TRUE;
    }
    preview_close();
    return FALSE;
}
