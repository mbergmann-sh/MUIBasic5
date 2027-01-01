/*
 * MUIBasic5 - what compiled programs and the interpreter have in common.
 *
 * A compiled program is the intermediate code plus 68k code for it. Both use
 * the routines of mb5_vm.c: an operation without 68k code of its own calls
 * mb5_vm_step(). In a compiled program the upper 24 bits of an operation are
 * the place of its 68k code, so that jumps, RETURN, RESUME and errors can work
 * with places in the intermediate code, as in the interpreter.
 */
#ifndef MB5_NATIVE_H
#define MB5_NATIVE_H

#include <stdint.h>
#include "mb5_code.h"

#define MB5_OPERATION(word) ((word) & 0xFF)
#define MB5_PLACE(word)     ((uint32_t)(word) >> 8)

/* Start of struct mb5_vm; compiled code uses these fields, all of 4 bytes on
 * the Amiga, by their offset. */
struct mb5_hot {
    int32_t              pc;
    int32_t              stmt;      /* the STMT operation that is running */
    int32_t              error;     /* to be handled; -1: ERROR 0 */
    int32_t              status;    /* of mb5_vm_run(), or -1 */
    int32_t              channel;   /* 0 screen, -1 printer */
    struct slot         *slot;
    const int32_t       *code;
    const unsigned char *native;    /* 68k code, NULL in the interpreter */
    const volatile unsigned char *signal;     /* see below */
    void                *sp;
    int32_t              undo;      /* RND: 1 + the number before, or 0 */
};

enum mb5_hot_offset {
    MB5_HOT_PC = 0, MB5_HOT_STMT = 4, MB5_HOT_ERROR = 8, MB5_HOT_STATUS = 12,
    MB5_HOT_CHANNEL = 16, MB5_HOT_SLOT = 20, MB5_HOT_CODE = 24,
    MB5_HOT_NATIVE = 28, MB5_HOT_SIGNAL = 32, MB5_HOT_SP = 36,
    MB5_HOT_UNDO = 40
};

/* Bits of the byte at signal: tc_SigRecvd, bits 8 to 15. Ctrl-C, and Ctrl-E,
 * which stands for windows, timer and everything else poll() looks at. */
#define MB5_BREAK_BIT 4
#define MB5_WAKE_BIT  6

/* Size of a variable on the Amiga, and where its value is in it. */
#define MB5_SLOT_SIZE  16
#define MB5_SLOT_VALUE 8

struct mb5_vm;

/* The loaded program is a compiled one; signal is a byte with the bits
 * above. */
void mb5_vm_native(struct mb5_vm *vm, const unsigned char *native,
                   const volatile unsigned char *signal);

/* One operation, at vm->pc. */
void mb5_vm_step(struct mb5_vm *vm);

/* Goes on with the program until it leaves its 68k code: after an error or
 * when the status is set. In runtime/amiga. */
void mb5_enter(struct mb5_vm *vm, const void *place);

/* For runtime/amiga. Not 0: an error, or the result is too large or too small;
 * keyword: bit 16 set for DOUBLE. The result replaces the first number. */
int mb5_vm_math(int32_t keyword, double *d);
int mb5_vm_power(double *two);
void mb5_vm_random(struct mb5_vm *vm, double *d);
void mb5_vm_not_random(struct mb5_vm *vm);

#endif
