/*
 * MUIBasic5 - command line tool: files for the preprocessor.
 */
#ifndef MB5_CLI_PRE_H
#define MB5_CLI_PRE_H

#include "mb5_parse.h"
#include "mb5_pre.h"
#include "run.h"

/* For messages: name of the program and its included files. pre may be NULL. */
struct where {
    const char           *name;
    const struct mb5_pre *pre;
};

/* -I DIRECTORY and -D NAME or NAME=VALUE. Return 0 if there are too many. */
int pre_directory(const char *directory);
int pre_define(const char *name);

/* Does what is needed for the dialect; to gets the text for mb5_parse(). It
 * belongs to p or to the source. Returns 0 after printing an error. Call
 * mb5_pre_free() in any case. */
int pre_source(struct source *to, struct mb5_pre *p, const struct source *from,
               const char *name, int dialect);

/* The file a line number belongs to. */
const char *pre_file(const struct where *w, long line);

#endif
