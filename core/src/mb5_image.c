/*
 * MUIBasic5 - tables of a compiled program, as one block of data.
 *
 * All numbers have 32 bits, high byte first, places count from the start of
 * the block. Header (HEADER words): magic, version, size, variables, SUBs, DATA
 * values, texts, line numbers, words of code, place of the tables, of the
 * code, of the 68k code, processor (1: 68020 or better),
 * names of files at the end of the texts, machine code of the program: its place, size,
 * place and number of its relocations, 1 for Chip RAM, four places for libraries and Output(). Tables in that order: variables (type array common
 * shared, scope, name, local), SUBs (type fn suffix again, params, first, pc,
 * end, name, result, from, to, locals),
 * DATA (text, length, quoted, line), texts (text, length), numbers (number,
 * pc). Names and texts end with a 0.
 */
#include <stdlib.h>
#include <string.h>
#include "mb5_image.h"

#define MAGIC   0x4D423550L      /* MB5P */
#define VERSION 12
#define HEADER  23

void mb5_image_bytes(struct mb5_image *m, const void *s, long length)
{
    unsigned char *data;
    long room;

    if (m->failed)
        return;
    if (m->size + length > m->room) {
        room = (m->size + length) * 2 + 256;
        data = realloc(m->data, (size_t)room);
        if (!data) {
            m->failed = 1;
            return;
        }
        m->data = data;
        m->room = room;
    }
    if (length)
        memcpy(m->data + m->size, s, (size_t)length);
    m->size += length;
}

static void put_long(unsigned char *to, uint32_t n)
{
    to[0] = (unsigned char)(n >> 24);
    to[1] = (unsigned char)(n >> 16);
    to[2] = (unsigned char)(n >> 8);
    to[3] = (unsigned char)n;
}

void mb5_image_long(struct mb5_image *m, long n)
{
    unsigned char four[4];

    put_long(four, (uint32_t)n);
    mb5_image_bytes(m, four, 4);
}

static void patch(struct mb5_image *m, long at, long n)
{
    if (!m->failed)
        put_long(m->data + at, (uint32_t)n);
}

static void align(struct mb5_image *m)
{
    mb5_image_bytes(m, "\0\0\0", -m->size & 3);
}

/* Appends a text; its place goes to at. */
static void text(struct mb5_image *m, long at, const char *s, long length)
{
    patch(m, at, m->size);
    mb5_image_bytes(m, s ? s : "", s ? length : 0);
    mb5_image_bytes(m, "", 1);
}

long mb5_image_start(struct mb5_image *m, const struct mb5_program *p, int cpu)
{
    long i, tables, at;
    char four[4];

    memset(m, 0, sizeof *m);
    mb5_image_long(m, MAGIC);
    mb5_image_long(m, VERSION);
    mb5_image_long(m, 0);
    mb5_image_long(m, p->vars);
    mb5_image_long(m, p->subs);
    mb5_image_long(m, p->datas);
    mb5_image_long(m, p->texts);
    mb5_image_long(m, p->numbers);
    mb5_image_long(m, p->size);
    mb5_image_long(m, HEADER * 4);
    mb5_image_long(m, 0);
    mb5_image_long(m, 0);
    mb5_image_long(m, cpu);
    mb5_image_long(m, p->files);
    mb5_image_long(m, 0);
    mb5_image_long(m, p->machine.size);
    mb5_image_long(m, 0);
    mb5_image_long(m, p->machine.relocs);
    mb5_image_long(m, p->machine.chip);
    for (i = 0; i < MB5_BASES; i++)
        mb5_image_long(m, p->machine.base[i]);
    tables = m->size;
    for (i = 0; i < p->vars; i++) {
        four[0] = p->var[i].type;
        four[1] = p->var[i].array;
        four[2] = p->var[i].common;
        four[3] = p->var[i].shared;
        mb5_image_bytes(m, four, 4);
        mb5_image_long(m, p->var[i].scope);
        mb5_image_long(m, 0);
        mb5_image_long(m, p->var[i].local);
    }
    for (i = 0; i < p->subs; i++) {
        four[0] = p->sub[i].type;
        four[1] = p->sub[i].fn;
        four[2] = p->sub[i].suffix;
        four[3] = (char)p->sub[i].again;
        mb5_image_bytes(m, four, 4);
        mb5_image_long(m, p->sub[i].params);
        mb5_image_long(m, p->sub[i].first);
        mb5_image_long(m, p->sub[i].pc);
        mb5_image_long(m, p->sub[i].end);
        mb5_image_long(m, 0);
        mb5_image_long(m, p->sub[i].result);
        mb5_image_long(m, p->sub[i].from);
        mb5_image_long(m, p->sub[i].to);
        mb5_image_long(m, p->sub[i].locals);
    }
    for (i = 0; i < p->datas; i++) {
        mb5_image_long(m, 0);
        mb5_image_long(m, p->data[i].length);
        mb5_image_long(m, p->data[i].quoted);
        mb5_image_long(m, p->data[i].line);
    }
    for (i = 0; i < p->texts; i++) {
        mb5_image_long(m, 0);
        mb5_image_long(m, p->text[i].length);
    }
    for (i = 0; i < p->numbers; i++) {
        mb5_image_long(m, p->number[i].number);
        mb5_image_long(m, p->number[i].pc);
    }
    at = tables + 8;
    for (i = 0; i < p->vars; i++, at += 16)     /* only CHAIN needs names */
        if (p->var[i].name && !p->var[i].scope)
            text(m, at, p->var[i].name, (long)strlen(p->var[i].name));
    at += p->subs * 40L - 8;
    for (i = 0; i < p->datas; i++, at += 16)
        text(m, at, p->data[i].text, p->data[i].length);
    for (i = 0; i < p->texts; i++, at += 8)
        text(m, at, p->text[i].s, p->text[i].length);
    align(m);
    patch(m, 56, m->size);
    mb5_image_bytes(m, p->machine.data, p->machine.size);
    align(m);
    patch(m, 64, m->size);
    for (i = 0; i < p->machine.relocs; i++)
        mb5_image_long(m, p->machine.reloc[i]);
    patch(m, 40, m->size);
    at = m->size;
    for (i = 0; i < p->size; i++)
        mb5_image_long(m, p->code[i]);
    return at;
}

void mb5_image_place(struct mb5_image *m, long code, long pc, long place)
{
    if (!m->failed)
        patch(m, code + pc * 4, place << 8 | m->data[code + pc * 4 + 3]);
}

void mb5_image_end(struct mb5_image *m, long native)
{
    align(m);
    patch(m, 44, native);
    patch(m, 8, m->size);
}

/* -------------------------------------------------------- the other end --- */

int mb5_image_check(const unsigned char *data, long size, int cpu)
{
    const int32_t *w = (const int32_t *)(const void *)data;

    return size >= HEADER * 4 && w[0] == MAGIC && w[1] == VERSION &&
           w[2] == size && w[12] <= cpu;
}

void mb5_image_close(struct mb5_program *p)
{
    free(p->var);
    free(p->sub);
    free(p->data);
    free(p->text);
    free(p->number);
    memset(p, 0, sizeof *p);
}

int mb5_image_open(struct mb5_program *p, const unsigned char **native,
                   const unsigned char *data)
{
    const int32_t *w = (const int32_t *)(const void *)data;
    const char *four;
    int i;

    memset(p, 0, sizeof *p);
    if (w[0] != MAGIC || w[1] != VERSION)
        return 0;
    p->vars = p->own = (int)w[3];
    p->subs = (int)w[4];
    p->datas = (int)w[5];
    p->texts = (int)w[6];
    p->numbers = (int)w[7];
    p->files = (int)w[13];
    p->size = p->entry = w[8];
    p->machine.data = (unsigned char *)data + w[14];
    p->machine.size = w[15];
    p->machine.reloc = (long *)(w + w[16] / 4);      /* this runs only on the Amiga */
    p->machine.relocs = (int)w[17];
    p->machine.chip = (int)w[18];
    for (i = 0; i < MB5_BASES; i++)
        p->machine.base[i] = w[19 + i];
    p->code = (int32_t *)(w + w[10] / 4);
    *native = data + w[11];
    p->var = calloc((size_t)p->vars + 1, sizeof *p->var);
    p->sub = calloc((size_t)p->subs + 1, sizeof *p->sub);
    p->data = calloc((size_t)p->datas + 1, sizeof *p->data);
    p->text = calloc((size_t)p->texts + 1, sizeof *p->text);
    p->number = calloc((size_t)p->numbers + 1, sizeof *p->number);
    if (!p->var || !p->sub || !p->data || !p->text || !p->number)
        return 0;
    w += w[9] / 4;
    for (i = 0; i < p->vars; i++, w += 4) {
        four = (const char *)w;
        p->var[i].type = four[0];
        p->var[i].array = four[1];
        p->var[i].common = four[2];
        p->var[i].shared = four[3];
        p->var[i].scope = (int)w[1];
        p->var[i].local = (int)w[3];
        p->var[i].name = w[2] ? (char *)data + w[2] : NULL;
    }
    for (i = 0; i < p->subs; i++, w += 10) {
        four = (const char *)w;
        p->sub[i].type = four[0];
        p->sub[i].fn = four[1];
        p->sub[i].suffix = four[2];
        p->sub[i].params = (int)w[1];
        p->sub[i].first = (int)w[2];
        p->sub[i].pc = w[3];
        p->sub[i].end = w[4];
        p->sub[i].again = four[3];
        p->sub[i].result = (int)w[6];
        p->sub[i].from = (int)w[7];
        p->sub[i].to = (int)w[8];
        p->sub[i].locals = (int)w[9];
    }
    for (i = 0; i < p->datas; i++, w += 4) {
        p->data[i].text = (char *)data + w[0];
        p->data[i].length = w[1];
        p->data[i].quoted = (int)w[2];
        p->data[i].line = w[3];
    }
    for (i = 0; i < p->texts; i++, w += 2) {
        p->text[i].refs = 1;
        p->text[i].s = (char *)data + w[0];
        p->text[i].length = w[1];
    }
    for (i = 0; i < p->numbers; i++, w += 2) {
        p->number[i].number = w[0];
        p->number[i].pc = w[1];
    }
    return 1;
}
