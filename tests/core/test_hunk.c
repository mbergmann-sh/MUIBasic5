/*
 * MUIBasic5 - test for object files and libraries: test_hunk first.o three.lib
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mb5_asm.h"

static int good, wrong;

static void check(const char *what, int ok)
{
    if (ok)
        good++;
    else {
        wrong++;
        printf("wrong: %s\n", what);
    }
}

static unsigned char *load(const char *name, long *size)
{
    unsigned char *p = malloc(4096);
    FILE *f = fopen(name, "rb");

    if (!p || !f) {
        printf("no file %s\n", name);
        exit(20);
    }
    *size = (long)fread(p, 1, 4096, f);
    fclose(f);
    return p;
}

static int is(const struct mb5_machine *m, const char *want)
{
    char got[1024] = "";
    long i;

    for (i = 0; i < m->size && i < 500; i++)
        sprintf(got + 2 * i, "%02X", m->data[i]);
    if (!strcmp(got, want))
        return 1;
    printf("  want %s\n  got  %s\n  %s\n", want, got, m->message);
    return 0;
}

static int try(const unsigned char *data, long size, const char *message)
{
    unsigned char *copy = malloc(size ? (size_t)size : 1);       /* its end is watched */
    struct mb5_machine m;
    int ok;

    memset(&m, 0, sizeof m);
    memcpy(copy, data, (size_t)size);
    ok = mb5_object(&m, copy, size) && mb5_link(&m);
    if (message && (ok || !strstr(m.message, message))) {
        printf("  %d %s\n", ok, m.message);
        ok = -1;
    }
    mb5_machine_free(&m);
    free(copy);
    return ok;
}

int main(int argc, char **argv)
{
    static const long places[] = {0x02, 0x10, 0x1A, 0x24, 0x28, 0x2C, 0x46};
    static const unsigned char program[] = {0, 0, 3, 0xF3, 0, 0, 0, 0};
    unsigned char *first, *lib, keep;
    long first_size, lib_size, i;
    struct mb5_machine m;
    struct mb5_asm_text t;
    int n, k;

    if (argc < 3)
        return 20;
    first = load(argv[1], &first_size);
    lib = load(argv[2], &lib_size);

    memset(&m, 0, sizeof m);
    check("first.o", mb5_object(&m, first, first_size));
    check("three.lib", mb5_object(&m, lib, lib_size));
    check("link", mb5_link(&m));
    check("block", is(&m, "203C00000048" "6100003C" "41FA0014" "223900000028" "343C1234"
                          "D1B900000040" "4E75" "4D423500" "00000000" "0000002800000038"
                          "000000000000000000000000" "70034E75" "00000000"
                          "4EB90000003C4E75"));
    for (n = 0, k = 0; k < m.relocs; k++)
        for (i = 0; i < 7; i++)
            n += m.reloc[k] == places[i];
    check("relocations", m.relocs == 7 && n == 7);
    check("Chip RAM", m.chip == 1);
    check("unused", mb5_symbol_find(&m, "_unused") < 0);
    mb5_machine_free(&m);

    /* second needs third, which stands in front of it; asked for by assembler */
    memset(&m, 0, sizeof m);
    memset(&t, 0, sizeof t);
    t.text = " jsr _second\n";
    t.length = (long)strlen(t.text);
    t.line = 1;
    check("source", mb5_assemble(&m, &t, 1, 0, 0) && mb5_object(&m, lib, lib_size) && mb5_link(&m));
    check("source and library", m.size > 8 && m.data[5] == 8 && m.relocs == 2);
    mb5_machine_free(&m);

    memset(&m, 0, sizeof m);
    check("same name twice", mb5_object(&m, first, first_size) && !mb5_object(&m, first, first_size) &&
                             strstr(m.message, "two files have this name: _first"));
    mb5_machine_free(&m);

    check("missing name", try(first, first_size, "nobody has this name") == 0);
    check("program", try(program, 8, "no object file") == 0);
    check("text", try((const unsigned char *)"PRINT \"Hi\"\n", 11, "no object file") == 0);
    check("empty", try(first, 0, "no object file") == 0);
    for (i = 0; i < first_size; i++)             /* nothing broken may crash */
        try(first, i, NULL);
    for (i = 0; i < first_size + lib_size; i++) {
        unsigned char *p = i < first_size ? first + i : lib + i - first_size;

        keep = *p;
        for (k = 0; k < 4; k++) {
            *p = (unsigned char)(k == 0 ? 0xFF : k == 1 ? 0 : k == 2 ? keep ^ 1 : keep ^ 0x80);
            if (i < first_size)
                try(first, first_size, NULL);
            else
                try(lib, lib_size, NULL);
        }
        *p = keep;
    }
    free(first);
    free(lib);
    printf("hunk: %d good, %d wrong\n", good, wrong);
    return wrong != 0;
}
