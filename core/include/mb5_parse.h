/*
 * MUIBasic5 - parser: source text to syntax tree.
 *
 * The tree points into the source text, so the text has to stay in memory as
 * long as the tree. No AmigaOS calls.
 */
#ifndef MB5_PARSE_H
#define MB5_PARSE_H

#include "mb5_lex.h"

enum mb5_kind {
    /* expressions */
    MB5_N_EMPTY,        /* an argument left out: LOCATE ,5 */
    MB5_N_NUMBER,
    MB5_N_STRING,       /* text with its quotes */
    MB5_N_ATOM,
    MB5_N_NAME,         /* variable, or a function without arguments */
    MB5_N_INDEX,        /* name(...): array element or function call */
    MB5_N_MEMBER,       /* base->name, base->name(...) */
    MB5_N_ADDRESS,      /* @name */
    MB5_N_INDIRECT,     /* *%address, *&address, *!address */
    MB5_N_UNARY,        /* op */
    MB5_N_BINARY,       /* op */
    MB5_N_FUNCTION,     /* built in; op is the keyword */
    MB5_N_WORD,         /* a keyword, letter or sign belonging to a statement */
    MB5_N_POINT,        /* (x,y); op is STEP or -1 */
    MB5_N_RECT,         /* (x1,y1)-(x2,y2) */
    /* statements */
    MB5_N_BLOCK,        /* list of statements */
    MB5_N_LABEL,        /* name: or a line number */
    MB5_N_COMMAND,      /* op is the keyword, children are the arguments */
    MB5_N_ASSIGN,       /* target, value; op + or - for ++x, --x */
    MB5_N_CALL,         /* name, index or INVOKE */
    MB5_N_IF,           /* condition, block, [block] */
    MB5_N_FOR,          /* variable, from, to, step or empty, block */
    MB5_N_LOOP,         /* op WHILE or REPEAT: condition, block;
                           op DO: condition in front or empty, condition behind
                           or empty, block */
    MB5_N_CASE,         /* op CASE: pairs of condition and block;
                           op TYPECASE: variable, pairs of class and block;
                           op SELECT: value, pairs of a word CASE and block.
                           Below CASE, nothing for ELSE: values, words TO with
                           two, words with a comparison and one */
    MB5_N_ON,           /* op GOTO, GOSUB, CALL: event or value, targets */
    MB5_N_DATA,         /* one word for each value, text without blanks */
    MB5_N_DIM,          /* op DIM, SHARED, CONST, LONGINT, ...: variables */
    MB5_N_VARIABLE,     /* declared variable: dimensions, attributes */
    MB5_N_SUB,          /* op SUB, FUNCTION, METHOD: parameters, words, block */
    MB5_N_DEFFN,        /* parameters, expression */
    MB5_N_TYPE,         /* op STRUCT, CLASS: members; tname is the parent */
    MB5_N_GENERIC,      /* parameters, ON clauses */
    MB5_N_DECLARE,      /* op FUNCTION, SUB, STRUCT, CLASS, GENERIC */
    MB5_N_PARAMS,       /* list of variables */
    MB5_N_TARGET,       /* label or line number used by GOTO and others */
    MB5_N_DIRECTIVE     /* #include and others; the whole line as text */
};

/* op of a node is the index of a keyword, or one of these: */
enum {
    MB5_OP_SIGN = 1000,     /* + character */
    MB5_OP_LE   = 2000,     /* <= and =< */
    MB5_OP_GE,              /* >= and => */
    MB5_OP_NE               /* <> and >< */
};

/* Types of values; the letters are those of the source where it has one. */
enum {
    MB5_TY_NONE = 0, MB5_TY_INTEGER = '%', MB5_TY_LONG = '&',
    MB5_TY_SINGLE = '!', MB5_TY_DOUBLE = '#', MB5_TY_STRING = '$',
    MB5_TY_ATOM = 'a', MB5_TY_BYTE = 'b', MB5_TY_OBJECT = 'o'
};

/* Flags */
enum {
    MB5_F_ARRAY    = 1,   /* written with brackets, or the end of a range */
    MB5_F_SHARED   = 2,   /* DIM SHARED */
    MB5_F_IMPLICIT = 4,   /* CALL left out */
    MB5_F_POINTER  = 8,   /* Type *name */
    MB5_F_FN       = 32,  /* FN name: not the name of a variable or SUB */
    MB5_F_PAREN    = 64,  /* (expression): an argument passed by value */
    MB5_F_WRONG    = 128, /* command ERROR in place of a statement with an
                             error; type is the number, 2 or 22 */
    MB5_F_JUMP     = 16   /* THEN name: mb5_check() decides if it is GOTO */
};

struct mb5_node {
    unsigned char    kind;
    unsigned char    type;     /* MB5_TY_, from suffix or declaration; '#' for
                                  a command with a # in front of a file */
    unsigned char    want;     /* n number, s string, x both, 0 not checked */
    unsigned char    flags;
    unsigned char    suffix;   /* type character of a name, 0 if none */
    short            op;       /* -1 if there is none */
    long             line;     /* from 1 */
    long             column;   /* from 1 */
    const char      *text;     /* in the source; name without type character */
    long             length;   /* MB5_N_BLOCK: line of the word that ends it */
    const char      *tname;    /* name of a STRUCT or CLASS type */
    long             tlength;
    struct mb5_node *child, *next;
};

enum mb5_error_code {
    MB5_E_NONE,
    MB5_E_MEMORY,
    MB5_E_SYNTAX,           /* unexpected word or character */
    MB5_E_EXPRESSION,       /* an expression is missing */
    MB5_E_EXPECTED,         /* expected: detail */
    MB5_E_NO_END,           /* block without its end: detail */
    MB5_E_NO_START,         /* end without its block: detail */
    MB5_E_NESTING,          /* too deep */
    /* from the check of the finished tree */
    MB5_E_TYPE,             /* number and text mixed */
    MB5_E_LABEL_UNKNOWN,
    MB5_E_LABEL_TWICE,
    MB5_E_NAME_UNKNOWN,
    MB5_E_NAME_TWICE,
    MB5_E_ARGUMENTS,        /* wrong number of arguments */
    MB5_E_NOT_CALLABLE,     /* SUB only for callbacks or tasks */
    MB5_E_TYPE_UNKNOWN,
    MB5_E_NOT_A_CLASS,
    MB5_E_COMBINATION,      /* arguments do not go together */
    /* like MB5_E_EXPRESSION: something else is there */
    MB5_E_NO_NAME,
    MB5_E_NO_VARIABLE,
    MB5_E_NO_ARRAY,
    MB5_E_NO_LABEL,
    MB5_E_NO_LETTER,
    MB5_E_RECORDS,          /* two records of different TYPEs: the second */
    MB5_E_MACHINE,          /* ASSEM, EXTERNAL, object files: detail says what */
    MB5_E_COUNT
};

struct mb5_error {
    enum mb5_error_code code;
    long        line, column;
    const char *detail;     /* a word, not terminated by 0; may be NULL */
    long        length;
};

/* Called for every error; parsing goes on with the next line. */
typedef void (*mb5_report)(void *ctx, const struct mb5_error *e);

/* What ASSEM and EXTERNAL need to know; the caller reads the files. */
struct mb5_machine_files {
    int cpu, fpu;               /* as for mb5_assemble() */
    int files;
    const struct mb5_object_file {
        const char          *name;
        const unsigned char *data;
        long                 size;
    } *file;
};

struct mb5_tree {
    struct mb5_node *root;      /* MB5_N_BLOCK, NULL without memory */
    enum mb5_dialect dialect;
    long             errors;
    long             hard;      /* those an interpreter cannot leave until the
                                   line is reached: blocks, double names */
    void            *memory;
    const struct mb5_machine_files *machine;    /* NULL: no files, every processor */
};

/* The source is plain text. Always call mb5_tree_free() afterwards. A tree
 * with errors may be checked and made into code if none of them is hard. */
void mb5_parse(struct mb5_tree *tree, const char *source, long length,
               enum mb5_dialect dialect, mb5_report report, void *ctx);
void mb5_tree_free(struct mb5_tree *tree);

/* Labels, names, types. Needs a tree without hard errors. Turns THEN name into
 * GOTO where the name is a label. Returns the number of
 * errors, also added to tree->errors. */
long mb5_check(struct mb5_tree *tree, mb5_report report, void *ctx);

/* True if a program with such an error cannot even be started. */
int mb5_error_hard(enum mb5_error_code code);

/* English text of an error, for tools without a catalogue. */
const char *mb5_error_text(enum mb5_error_code code);
/* What to print behind it, not terminated by 0, or NULL. An error at the end of a
 * line has words for that. */
const char *mb5_error_detail(const struct mb5_error *e, long *length);

/* Memory that lives as long as the tree. Zeroed; NULL if there is none. */
void *mb5_tree_alloc(struct mb5_tree *tree, unsigned long size);

/* Type of a built-in function as in mb5_syntax.h, 0 for other keywords. */
/* GTSL_MIN and so on: the number behind GT_TagBase, or -1 */
int mb5_gadget_tag(const char *text, long length);
/* BUTTON_KIND and so on: its number in gadtools.library, or 0 */
int mb5_gadget_kind(const struct mb5_node *n);
int mb5_function_type(int keyword);

#endif
