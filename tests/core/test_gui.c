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

static struct mb5_gui *parse(const char *inside)
{
    char text[600], message[80];
    long line;

    sprintf(text, "MBGUI 1\nAPPLICATION\n%sEND\n", inside);
    return mb5_gui_read(text, (long)strlen(text), &line, message);
}

static struct mb5_gui *called(struct mb5_gui *root, const char *name)
{
    struct mb5_gui *g;

    for (g = root; g && strcmp(g->name, name); g = mb5_gui_next(g, root))
        ;
    return g;
}

/* The tree in short: name(children) */
static void shape(const struct mb5_gui *g, char *to)
{
    const struct mb5_gui *c;

    strcat(to, *g->name ? g->name : mb5_gui_kind_name(g->kind));
    if (!g->child)
        return;
    strcat(to, "(");
    for (c = g->child; c; c = c->next) {
        shape(c, to);
        strcat(to, c->next ? " " : ")");
    }
}

static void looks(const char *what, const struct mb5_gui *root, const char *want)
{
    char got[1000] = "";

    shape(root, got);
    if (strcmp(got, want))
        printf("got  %s\nwant %s\n", got, want);
    is(what, !strcmp(got, want));
}

static void editing(void)
{
    struct mb5_gui *r = parse(""), *g;
    char name[32];
    int n;

    is("no place without a window", !mb5_gui_add(r, NULL, MB5_GUI_BUTTON, "b") &&
       !mb5_gui_add(r, r, MB5_GUI_ITEM, "i"));
    g = mb5_gui_add(r, r, MB5_GUI_WINDOW, "w");
    mb5_gui_add(r, g, MB5_GUI_GROUP, "g");
    mb5_gui_add(r, called(r, "g"), MB5_GUI_BUTTON, "a");
    mb5_gui_add(r, called(r, "a"), MB5_GUI_STRING, "c");
    mb5_gui_add(r, called(r, "a"), MB5_GUI_STRING, "b");
    mb5_gui_add(r, called(r, "a"), MB5_GUI_WINDOW, "v");
    mb5_gui_add(r, r, MB5_GUI_LIST, "l");
    looks("into, behind and out", r, "APPLICATION(w(g(a b c)) v(l))");
    mb5_gui_add(r, called(r, "b"), MB5_GUI_ITEM, "i");
    mb5_gui_add(r, called(r, "i"), MB5_GUI_SEPARATOR, "s");
    mb5_gui_add(r, called(r, "i"), MB5_GUI_MENU, "m");
    mb5_gui_add(r, called(r, "a"), MB5_GUI_ITEM, "j");
    looks("menus", r, "APPLICATION(w(MENUS(MENU(i s) m(j)) g(a b c)) v(l))");
    is("menus once", !mb5_gui_add(r, called(r, "w"), MB5_GUI_MENUS, "x"));
    g = called(r, "b");
    is("up", mb5_gui_move(g, 0));
    is("up, out", mb5_gui_move(g, 0));
    looks("moved", r, "APPLICATION(w(MENUS(MENU(i s) m(j)) b g(a c)) v(l))");
    is("not before the menus", !mb5_gui_move(g, 0));
    is("down, in", mb5_gui_move(g, 1) && g->parent == called(r, "g") && g->next == called(r, "a"));
    g = called(r, "c");
    is("down, out", mb5_gui_move(g, 1) && g->parent == called(r, "w"));
    looks("at the end", r, "APPLICATION(w(MENUS(MENU(i s) m(j)) g(b a) c) v(l))");
    is("to the next window", mb5_gui_move(g, 1) && g->parent == called(r, "v") &&
       g->next == called(r, "l") && mb5_gui_move(g, 0));
    looks("and back", r, "APPLICATION(w(MENUS(MENU(i s) m(j)) g(b a) c) v(l))");
    is("window", mb5_gui_move(called(r, "v"), 0) && !mb5_gui_move(called(r, "v"), 0) &&
       r->child == called(r, "v"));
    mb5_gui_set(called(r, "a"), "OnClick", "*OPEN v");
    is("rename", mb5_gui_rename(r, called(r, "v"), "other") &&
       !strcmp(mb5_gui_get(called(r, "a"), "OnClick"), "*OPEN other"));
    mb5_gui_rename(r, called(r, "a"), "a1");
    g = mb5_gui_twice(r, called(r, "g"));
    is("twice", g != NULL);
    looks("new names", r, "APPLICATION(other(l) w(MENUS(MENU(i s) m(j)) g(b a1) g1(b1 a2) c))");
    is("with its properties", !strcmp(mb5_gui_get(called(r, "a2"), "OnClick"), "*OPEN other"));
    is("not the application", !mb5_gui_twice(r, r));
    mb5_gui_free_name(r, "A", name);
    is("free name", !strcmp(name, "A3"));
    for (n = 0; n < 40; n++)                     /* every step is a tree again */
        mb5_gui_move(called(r, "b1"), n / 7 % 2);
    g = mb5_gui_copy(r);
    mb5_gui_free(r);
    mb5_gui_free(g);

    /* a group around something that is there already, and away again */
    r = parse("WINDOW w\nLIST l\nEND\nGROUP g\nEND\nBUTTON b\nEND\nEND\n"
              "WINDOW v\nMENUS\nMENU m\nITEM i\nEND\nEND\nEND\nREGISTER r\nGROUP p\n"
              "TEXT t\nEND\nEND\nEND\nEND\n");
    g = mb5_gui_wrap(called(r, "l"));
    is("wrap", g && g->kind == MB5_GUI_GROUP);
    looks("in a group", r, "APPLICATION(w(GROUP(l) g b) v(MENUS(m(i)) r(p(t))))");
    is("unwrap", g && mb5_gui_unwrap(g) == called(r, "l"));
    looks("as before", r, "APPLICATION(w(l g b) v(MENUS(m(i)) r(p(t))))");
    is("down into an empty group", mb5_gui_move(called(r, "l"), 1));
    looks("there it is", r, "APPLICATION(w(g(l) b) v(MENUS(m(i)) r(p(t))))");
    is("only gadgets", !mb5_gui_wrap(r) && !mb5_gui_wrap(called(r, "w")) &&
       !mb5_gui_wrap(called(r, "m")) && !mb5_gui_wrap(called(r, "i")));
    is("no group", !mb5_gui_unwrap(called(r, "l")) && !mb5_gui_unwrap(called(r, "p")) &&
       !mb5_gui_unwrap(called(r, "w")));
    is("drop into it", mb5_gui_drop(called(r, "b"), called(r, "g")));
    looks("dropped", r, "APPLICATION(w(g(b l)) v(MENUS(m(i)) r(p(t))))");
    is("drop behind it", mb5_gui_drop(called(r, "b"), called(r, "l")));
    is("out of it, behind the menus", mb5_gui_drop(called(r, "l"), called(r, "i")));
    looks("dropped again", r, "APPLICATION(w(g(b)) v(MENUS(m(i)) l r(p(t))))");
    is("first in the window", mb5_gui_drop(called(r, "t"), called(r, "v")));
    looks("behind the menus", r, "APPLICATION(w(g(b)) v(MENUS(m(i)) t l r(p)))");
    is("not into itself", !mb5_gui_drop(called(r, "g"), called(r, "b")) &&
       !mb5_gui_drop(called(r, "g"), called(r, "g")) && !mb5_gui_drop(r, called(r, "g")));
    is("a page needs a register", mb5_gui_drop(called(r, "p"), called(r, "w")) &&
       called(r, "p")->parent == called(r, "w"));
    is("an empty group", mb5_gui_unwrap(called(r, "p")) == called(r, "w"));
    mb5_gui_free(r);

    /* an item goes from menu to menu, a page stays in its register */
    r = parse("WINDOW w\nMENUS\nMENU m\nITEM i\nEND\nEND\nMENU n\nEND\nEND\n"
              "REGISTER r\nGROUP p\nEND\nGROUP q\nEND\nEND\nEND\n");
    g = called(r, "i");
    is("item to the next menu", mb5_gui_move(g, 1) && g->parent == called(r, "n"));
    is("and back", mb5_gui_move(g, 0) && g->parent == called(r, "m") && !mb5_gui_move(g, 0));
    mb5_gui_free(r);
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
    editing();
    printf("test_gui: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
