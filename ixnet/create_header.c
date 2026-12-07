/*
 * Revision 1.3  2026/12/07  ChatGPT modifications (JJ)
 *
 *  Use __asm__ and __volatile__ for GCC 2.95.3 compatibility.
 *
 * Revision 1.2  2026/12/07  Bernie Innocenti
 *
 *  Generate internal header definitions from compiler assembly
 *  output instead of executing a target-specific program (PR #5).
 *
 * Revision 1.1
 *
 *  Original implementation using printf() to generate internal
 *  header definitions.
 *
 */

/* The offsets of ix_internals.h, compiled to assembly as
   library/create_header.c is. */

#define _KERNEL
#include "ixnet.h"
#include <stddef.h>

#define DEFINE(text, val) __asm__ __volatile__ ("\n->" text : : "i" (val))

void create_header(void)
{
  DEFINE ("IXNETBASE_SIZEOF (IXNETBASE_C_PRIVATE + %c0)",
	  sizeof (struct ixnet_base) - offsetof (struct ixnet_base, ix_seg_list) - 4);
}
