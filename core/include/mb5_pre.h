/*
 * MUIBasic5 - preprocessor: #include, #define, #ifdef and others, for the
 * dialects ACE and MB5. The result is one text for mb5_parse(). Lines that do
 * not follow each other in their file have a mark in front, so that messages
 * name the right place. No AmigaOS calls: files come from the caller.
 */
#ifndef MB5_PRE_H
#define MB5_PRE_H

/* A line number of the tree, of errors and of code: file and line. File 0 is
 * the program, the others are numbered as they were included. */
#define MB5_LINE_BITS 20
#define MB5_LINE(number)      ((number) & ((1L << MB5_LINE_BITS) - 1))
#define MB5_LINE_FILE(number) ((number) >> MB5_LINE_BITS)

/* A mark: this character, the line number in digits, a line feed. */
#define MB5_LINE_MARK '\001'

struct mb5_pre_files {
    /* Reads a file. system: #include <name>; from is the file with the line.
     * *name is the name it was found with. Text and name come from malloc().
     * Returns 0 if there is no such file. */
    int  (*read)(void *ctx, const char *wanted, int system, const char *from,
                 char **text, long *length, char **name);
    void *ctx;
};

struct mb5_pre {
    char  *text;
    long   length;
    char **file;             /* names of the included files; file[0] is NULL */
    int    files;
    /* error: NULL or what is wrong */
    const char *error;
    long   line;
    char  *detail;           /* belongs to the error, or NULL */
};

/* name: of the program. define: NULL or names with or without =value, the last
 * one NULL. Returns 0 after an error. Call mb5_pre_free() in any case. */
int mb5_preprocess(struct mb5_pre *p, const char *text, long length,
                   const char *name, const char *const *define,
                   const struct mb5_pre_files *files);
void mb5_pre_free(struct mb5_pre *p);

#endif
