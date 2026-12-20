/*
 * Revision 1.2  2026/12/20  ChatGPT modifications (JJ)
 *
 *  Correct the 68000 integer arithmetic inline assembly.
 *  Use explicit data-register output operands rather than assuming
 *  allocation to d0 and d1. Preserve the existing instruction
 *  sequences, early-clobber constraints and assembler formatting.
 *
 * Revision 1.1  2026/12/03  Bernie Innocenti
 *
 *  Use early-clobber outputs for mulu() and divmodu() and remove
 *  output registers from the clobber lists (PR #3).
 *
 */

#ifndef _COMMON_H_
#define _COMMON_H_

#include <exec/types.h>
#undef FLOAT

#include "types.h"
#define FLOAT SFVALUE

#define lowpart(a) ((unsigned short)a)
#define highpart(a) ((unsigned short)((a)>>16))

static inline unsigned long
mulu (unsigned long U, unsigned long V)
{
  unsigned long result;

  asm volatile ("
    movel	%1,%0
    movel	%2,d1
    movel	%0,d2
    movel	d1,d3
    swap	d2
    swap	d3
    mulu	d1,d2
    mulu	%0,d3
    mulu	d1,%0
    addw	d3,d2
    swap	d2
    clrw	d2
    addl	d2,%0"
    : "=&d" (result)
    : "g" (U), "g" (V)
    : "d1", "d2", "d3");
  return result;
}

#define divmodu(q, r, n, d)                                            \
({ unsigned long rq, rr;                                               \
                                                                       \
   asm volatile ("                                                     \
    movel   %2,%0;                                                     \
    movel   %3,%1;                                                     \
    cmpl    #0xffff,%1;                                                \
    bhi     2f;                                                        \
    movel   %1,d3;                                                     \
    swap    %0;                                                        \
    movew   %0,d3;                                                     \
    beq     1f;                                                        \
    divu    %1,d3;                                                     \
    movew   d3,%0;                                                     \
   1:                                                                  \
    swap    %0;                                                        \
    movew   %0,d3;                                                     \
    divu    %1,d3;                                                     \
    movew   d3,%0;                                                     \
    swap    d3;                                                        \
    movew   d3,%1;                                                     \
    bra     5f;                                                        \
                                                                       \
   2:                                                                  \
    movel   %1,d3;                                                     \
    movel   %0,%1;                                                     \
    clrw    %1;                                                        \
    swap    %1;                                                        \
    swap    %0;                                                        \
    clrw    %0;                                                        \
    moveq   #15,d2;                                                    \
   3:                                                                  \
    addl    %0,%0;                                                     \
    addxl   %1,%1;                                                     \
    cmpl    %1,d3;                                                     \
    bhi     4f;                                                        \
    subl    d3,%1;                                                     \
    addqw   #1,%0;                                                     \
   4:                                                                  \
    dbra    d2,3b;                                                     \
                                                                       \
   5:"                                                                 \
   : "=&d" (rq), "=&d" (rr)                                            \
   : "g" (n), "g" (d)                                                  \
   : "d2", "d3");                                                      \
   q = rq; r = rr;})

#endif
