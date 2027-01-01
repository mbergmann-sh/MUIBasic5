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

#endif
