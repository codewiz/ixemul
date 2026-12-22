/*	$NetBSD: stddef.h,v 1.4 1994/10/26 00:56:26 cgd Exp $	*/

/*-
 * Copyright (c) 1990 The Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)stddef.h	5.5 (Berkeley) 4/3/91
 */

/*
 * Revision 1.4  2026/12/22  ChatGPT modifications (JJ)
 *
 *  Use the compiler-provided stddef.h for GCC 3 and later.
 *  Preserve partial __need_* inclusions by delegating before the
 *  legacy include guard. Retain the GCC 2.x implementation unchanged.
 *
 * Revision 1.3  2026/12/05  ChatGPT modifications (JJ)
 *
 *  Restore GCC 2.x compatibility with legacy BSD type macros for
 *  wchar_t and ptrdiff_t. Use the persistent GCC typedef guards
 *  to avoid conflicts with compiler-provided headers.
 *
 * Revision 1.2  2026/11/25  ChatGPT modifications (JJ)
 *  Use the compiler wchar_t type and honor the GCC typedef guard.
 *  Do not typedef the built-in C++ wchar_t type.
 *
 * Revision 1.1  2026/11/17  ChatGPT modifications (JJ)
 *  Fix ptrdiff_t definition for GCC 2.95.3 and newer GCC
 *  versions without conflicting with compiler headers.
 */

#if defined(__GNUC__) && (__GNUC__ >= 3)
#include_next <stddef.h>
#else

#ifndef _STDDEF_H_
#define _STDDEF_H_

#include <machine/ansi.h>

/* GCC's persistent typedef guard is _GCC_PTRDIFF_T. */
#ifdef __GNUC__
#ifndef _GCC_PTRDIFF_T
#if (__GNUC__ < 3) && defined(_BSD_PTRDIFF_T_)
typedef _BSD_PTRDIFF_T_ ptrdiff_t;
#elif defined(__PTRDIFF_TYPE__)
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#else
typedef int ptrdiff_t;
#endif
#define _GCC_PTRDIFF_T
#endif
#undef _BSD_PTRDIFF_T_
#else
#ifndef _BSD_PTRDIFF_T_
typedef int ptrdiff_t;
#define _BSD_PTRDIFF_T_
#endif
#endif

#ifdef	_BSD_SIZE_T_
typedef	_BSD_SIZE_T_	size_t;
#undef	_BSD_SIZE_T_
#endif

/* Older BSD headers use _BSD_WCHAR_T_ as a type macro.  GCC's
 * persistent typedef guard is _GCC_WCHAR_T, not _BSD_WCHAR_T_.
 */
#ifdef __GNUC__
#ifndef _GCC_WCHAR_T
#ifndef __cplusplus
#if (__GNUC__ < 3) && defined(_BSD_WCHAR_T_)
typedef _BSD_WCHAR_T_ wchar_t;
#elif defined(__WCHAR_TYPE__)
typedef __WCHAR_TYPE__ wchar_t;
#else
typedef int wchar_t;
#endif
#endif /* !__cplusplus */
#define _GCC_WCHAR_T
#endif
#undef _BSD_WCHAR_T_
#else
#ifndef _BSD_WCHAR_T_
#ifndef __cplusplus
typedef int wchar_t;
#endif
#define _BSD_WCHAR_T_
#endif
#endif

#ifndef	NULL
#define	NULL	0
#endif

#define	offsetof(type, member)	((size_t)(&((type *)0)->member))

#endif /* _STDDEF_H_ */

#endif /* GCC version */
