/*
 * MUIBasic5 - programs for QBasic and QuickBASIC become a new text. What was
 * changed is in the list of messages. The old file stays as it is.
 */
#include <stdio.h>
#include <string.h>
#include "ide.h"
#include "mb5_qbasic.h"

/* Texts must be in the order of enum mb5_note. */
typedef char texts_in_order[MSG_Q_INCLUDE - MSG_Q_RENAMED == MB5_Q_INCLUDE ? 1 : -1];

struct work {
    struct text text;
    LONG lines;                     /* of the new text so far */
    LONG count;                     /* messages */
    const char *name;               /* of the new text */
};

static int take(void *ctx, const char *s, long length)
{
    struct work *w = ctx;
    long i;

    for (i = 0; i < length; i++)
        w->lines += s[i] == '\n';
    return text_add(&w->text, s, length);
}

/* The line is that of the new text: two are added, and lines that end with _
 * become one. */
static void note(void *ctx, long line, enum mb5_note what, const char *word, long length)
{
    struct work *w = ctx;
    char shown[80], message[256];

    snprintf(shown, sizeof shown, "%.*s", (int)length, word);
    snprintf(message, sizeof message, txt(MSG_Q_RENAMED + what), shown);
    build_add(w->name, w->lines ? w->lines + 1 : line + 2, message);
    w->count++;
}

static int nothing(void *ctx, const char *s, long length)
{
    return 1;
}

static void note_change(void *ctx, long line, enum mb5_note what, const char *word, long length)
{
    char shown[80], message[256];

    if (what != MB5_Q_LEFT_OUT && what != MB5_Q_ZERO && what != MB5_Q_INCLUDE)
        return;                                  /* does the same as before */
    snprintf(shown, sizeof shown, "%.*s", (int)length, word);
    snprintf(message, sizeof message, txt(MSG_Q_RENAMED + what), shown);
    build_add(ctx, line, message);
}

/* A text that stays one for QBasic: what will not work on an Amiga. */
void convert_notes(const char *name, const char *text)
{
    mb5_qbasic_lines(text, strlen(text), nothing, NULL, note_change, (void *)name);
}

BOOL convert_qbasic(const char *path)
{
    struct work w;
    struct doc *d;
    char name[100], *data, *dot;
    LONG size;
    BOOL good;

    if (build_working()) {
        gui_status("%s", txt(MSG_STATUS_BUSY));
        return FALSE;
    }
    data = read_file(path, &size);
    if (!data) {
        gui_status(txt(MSG_ERR_READ), path);
        return FALSE;
    }
    if (!mb5_q_is_text(data, size)) {
        FreeVec(data);
        gui_status(txt(MSG_ERR_QBINARY), path);
        return FALSE;
    }
    snprintf(name, sizeof name - 4, "%s", (char *)FilePart((CONST_STRPTR)path));
    if ((dot = strrchr(name, '.')) && dot > name)
        *dot = '\0';
    strcat(name, "-mb5");
    memset(&w, 0, sizeof w);
    w.name = name;
    DoMethod(gui_messages, MUIM_List_Clear);
    good = mb5_qbasic(data, size, take, &w, note, &w) != 0;
    FreeVec(data);
    d = good ? doc_add("", w.text.s, FALSE) : NULL;
    FreeVec(w.text.s);
    if (!d) {
        gui_status("%s", txt(MSG_ERR_MEMORY));
        return FALSE;
    }
    doc_call(d, name, path);
    gui_status(txt(MSG_STATUS_QBASIC), d->name, w.count);
    return TRUE;
}
