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

/* For PRINT USING. bits are IEEE 64 bit, the sign is ignored, halves are
 * rounded up. digit receives values from 0 to 9.
 * fixed: value * 10^places as a whole number; returns the number of digits,
 * 0 for the value 0. digit needs MB5_NUM_FIXED + places.
 * digits: the first n digits; returns the exponent of the first one. */
#define MB5_NUM_FIXED 312
int mb5_num_fixed(uint64_t bits, int places, char *digit);
int mb5_num_digits(uint64_t bits, int n, char *digit);

struct mb5_constant {
    char     type;       /* % & ! # */
    int      base;       /* 10, or 8 and 16 for &O and &H */
    uint64_t bits;       /* the whole number, or the IEEE bits */
};

/* Reads a constant without sign at the start of s: digits, point, exponent,
 * type character, or &H and &O. Blanks between digits are skipped. Returns
 * its length, or -1 if the value is too large. */
long mb5_num_constant(const char *s, long length, struct mb5_constant *c);

/* The same, but always as IEEE 64 bit, whatever the type character: VAL,
 * READ and INPUT. */
long mb5_num_value(const char *s, long length, uint64_t *bits);

/* A whole number as IEEE 64 bit. */
void mb5_num_whole(int32_t value, uint64_t *bits);

/* Writes the digits of v, 0 to 9, and returns their number, at most 10. */
int mb5_num_whole_digits(uint32_t v, char *digit);

#endif
