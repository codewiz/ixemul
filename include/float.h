/*
 * Revision 1.1  2026/12/22  ChatGPT modifications (JJ)
 *
 *  Use compiler floating-point characteristics for GCC 3 and later.
 *  Retain machine/float.h compatibility macros and the legacy path.
 */

#if defined(__GNUC__) && (__GNUC__ >= 3)
#include_next <float.h>
#ifndef _MACHINE_FLOAT_H
#include <machine/float.h>
#endif
#else

#ifndef _FLOAT_H
#define _FLOAT_H

#include <machine/float.h>

#endif

#endif /* GCC version */
