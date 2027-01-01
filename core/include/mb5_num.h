/*
 * MUIBasic5 - decimal form of floating point numbers, as AmigaBASIC shows it.
 *
 * Works on the bits and with whole numbers only, so the result is exact and
 * the same on every machine and with every C library.
 */
#ifndef MB5_NUM_H
#define MB5_NUM_H

#include <stdint.h>

#define MB5_NUM_MAX 32   /* room for the longest result */

enum mb5_num_form {
    MB5_NUM_WHOLE,       /* 100000 */
    MB5_NUM_FRACTION,    /* .25 */
    MB5_NUM_EXPONENT     /* 1E+07 */
};

/* IEEE 32 bit, 7 digits / IEEE 64 bit, 16 digits. No blanks, no type mark. */
enum mb5_num_form mb5_num_single(uint32_t bits, char *out);
enum mb5_num_form mb5_num_double(uint64_t bits, char *out);

struct mb5_constant {
    char     type;       /* % & ! # */
    int      base;       /* 10, or 8 and 16 for &O and &H */
    uint64_t bits;       /* the whole number, or the IEEE bits */
};

/* Reads a constant without sign at the start of s: digits, point, exponent,
 * type character, or &H and &O. Blanks between digits are skipped. Returns
 * its length, or -1 if the value is too large. */
long mb5_num_constant(const char *s, long length, struct mb5_constant *c);

#endif
