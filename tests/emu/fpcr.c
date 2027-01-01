/* What the mathieee libraries do to the FPU; see runtime/amiga/sys.c. */
#include <exec/execbase.h>
#include <proto/exec.h>
#include <stdio.h>
#include "mb5_sys.h"

unsigned long __stack = 65536;

static unsigned long fpcr(void)
{
    register unsigned long d0 __asm__("d0") = 0;

    if (SysBase->AttnFlags & (AFF_68881 | AFF_68882 | AFF_FPU40))
        __asm__ volatile (".word 0xf200,0xb000" : "=d" (d0));  /* fmove.l fpcr,d0 */
    return d0;
}

int main(void)
{
    volatile double one = 1, three = 3;
    volatile float fone = 1, fthree = 3;

    printf("FPU flags $%lx\n", (unsigned long)SysBase->AttnFlags & 0x70);
    printf("at start: FPCR $%lx, 1/3 is %.17g and %.9g\n", fpcr(), one / three,
           fone / fthree);
    sys_start();
    printf("then:     FPCR $%lx, 1/3 is %.17g and %.9g\n", fpcr(), one / three,
           fone / fthree);
    return 0;
}
