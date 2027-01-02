/* MUIBasic5 - model of the GUI builder: the tree, .mbgui files, the check. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_gui.h"

static int good, wrong;

static void is(const char *what, int right)
{
    if (right)
        good++;
    else {
        wrong++;
        printf("wrong: %s\n", what);
    }
}

static void refuse(const char *text, long where)
{
    char message[80] = "";
    long line;
    struct mb5_gui *g = mb5_gui_read(text, (long)strlen(text), &line, message);

    is(text, !g && line == where && *message);
    mb5_gui_free(g);
}

static void finds(const char *inside, enum mb5_gui_wrong want)
{
    char text[400], message[80];
    enum mb5_gui_wrong why;
    struct mb5_gui *g;
    long line;

    sprintf(text, "MBGUI 1\nAPPLICATION\n%sEND\n", inside);
    g = mb5_gui_read(text, (long)strlen(text), &line, message);
    is(text, g != NULL);
    if (g) {
        mb5_gui_check(g, &why);
        if (why != want)
            printf("%d, not %d\n", why, want);
        is(inside, why == want);
    }
    mb5_gui_free(g);
}

int main(int argc, char **argv)
{
    static char file[20000];
    char message[80], *text, *again;
    struct mb5_gui *root, *copy, *w, *b, *g;
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    enum mb5_gui_wrong why;
    long size, line;
    int n;

    if (!f)
        return 20;
    size = (long)fread(file, 1, sizeof file - 1, f);
    fclose(f);
    root = mb5_gui_read(file, size, &line, message);
    is("the sample is read", root != NULL);
    if (!root)
        return 10;
    text = mb5_gui_write(root);
    is("the sample is written as it was", text && !strcmp(text, file));
    copy = mb5_gui_copy(root);
    again = mb5_gui_write(copy);
    is("a copy is the same", again && !strcmp(text, again));
    free(text);
    free(again);
    is("the sample is good", !mb5_gui_check(root, &why) && why == MB5_GUI_GOOD);
    for (n = 0, g = root; g; g = mb5_gui_next(g, root))
        n++;
    is("number of objects", n == 17);

    w = copy->child;
    b = mb5_gui_new(MB5_GUI_BUTTON, "last");
    mb5_gui_insert(w, NULL, b);
    is("first in the window", w->child == b && b->next->kind == MB5_GUI_MENUS);
    g = b->next;
    mb5_gui_remove(b);
    mb5_gui_insert(w, g, b);
    is("moved behind the menus", w->child == g && g->next == b && b->parent == w);
    is("default", !strcmp(mb5_gui_get(b, "Text"), "") && mb5_gui_number(copy, "Nothing") == 0);
    mb5_gui_set(b, "text", "a \"b\" |\344");
    mb5_gui_set(b, "ReAction.Frame", "x 1");
    is("capitals do not count", !strcmp(mb5_gui_get(b, "Text"), "a \"b\" |\344"));
    text = mb5_gui_write(copy);
    is("quotes are doubled", strstr(text, "Text = \"a \"\"b\"\" |\344\"\n") != NULL);
    is("unknown ones stay", strstr(text, "ReAction.Frame = \"x 1\"\n") != NULL);
    mb5_gui_free(copy);
    copy = mb5_gui_read(text, (long)strlen(text), &line, message);
    again = copy ? mb5_gui_write(copy) : NULL;
    is("and are read again", again && !strcmp(text, again));
    free(again);
    free(text);
    mb5_gui_set(root->child, "Open", "1");
    is("set", mb5_gui_number(root->child, "Open") == 1);
    mb5_gui_set(root->child, "Open", "0");
    text = mb5_gui_write(root);
    is("the default has no line", text && !strcmp(text, file));
    free(text);
    mb5_gui_free(copy);
    mb5_gui_free(root);

    text = "MBGUI 1\r\nAPPLICATION\r\n\r\nTitle=\"x\" \r\nWINDOW w\r\nEND\r\nEND\r\n";
    root = mb5_gui_read(text, (long)strlen(text), &line, message);
    is("a file from a PC", root && !strcmp(mb5_gui_get(root, "Title"), "x") &&
       !strcmp(root->child->name, "w"));
    mb5_gui_free(root);

    refuse("", 0);
    refuse("hello", 1);
    refuse("MBGUI 2\nAPPLICATION\nEND\n", 1);
    refuse("MBGUI 1\nWINDOW\nEND\n", 2);
    refuse("MBGUI 1\nAPPLICATION\nBUTTON\nEND\nEND\n", 3);
    refuse("MBGUI 1\nAPPLICATION\nWINDOW\nFROG\nEND\nEND\nEND\n", 4);
    refuse("MBGUI 1\nAPPLICATION\nTitle = \"x\nEND\n", 3);
    refuse("MBGUI 1\nAPPLICATION\nTitle = \"x\"y\nEND\n", 3);
    refuse("MBGUI 1\nTitle = x\n", 2);
    refuse("MBGUI 1\nAPPLICATION\nEND\nEND\n", 4);
    refuse("MBGUI 1\nAPPLICATION\n", 2);
    refuse("MBGUI 1\nAPPLICATION a b\nEND\n", 2);
    refuse("MBGUI 1\nAPPLICATION a123456789012345678901234567890123456789\nEND\n", 2);

    finds("", MB5_GUI_NO_WINDOW);
    finds("WINDOW w\nEND\n", MB5_GUI_GOOD);
    finds("WINDOW w\nEND\nWINDOW W\nEND\n", MB5_GUI_TWICE);
    finds("WINDOW print\nEND\n", MB5_GUI_KEYWORD);
    finds("WINDOW 1st\nEND\n", MB5_GUI_BAD_NAME);
    finds("WINDOW a.b\nEND\n", MB5_GUI_BAD_NAME);
    finds("WINDOW GuiMain\nEND\n", MB5_GUI_RESERVED);
    finds("WINDOW w\nBUTTON\nOnClick=w\nEND\nEND\n", MB5_GUI_TWICE);
    finds("WINDOW w\nBUTTON\nOnClick=\"two words\"\nEND\nEND\n", MB5_GUI_BAD_NAME);
    finds("WINDOW w\nBUTTON\nOnClick=\"*OPEN w\"\nEND\nEND\n", MB5_GUI_GOOD);
    finds("WINDOW w\nBUTTON\nOnClick=\"*OPEN v\"\nEND\nEND\n", MB5_GUI_BAD_EVENT);
    finds("WINDOW w\nBUTTON\nWeight=x\nEND\nEND\n", MB5_GUI_BAD_NUMBER);
    printf("test_gui: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
