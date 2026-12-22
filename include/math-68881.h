/******************************************************************\
*								   *
*  <math-68881.h>		last modified: 18 May 1989.	   *
*								   *
*  Copyright (C) 1989 by Matthew Self.				   *
*  You may freely distribute verbatim copies of this software	   *
*  provided that this copyright notice is retained in all copies.  *
*  You may distribute modifications to this software under the     *
*  conditions above if you also clearly note such modifications    *
*  with their author and date.			   	     	   *
*								   *
*  Note:  errno is not set to EDOM when domain errors occur for    *
*  most of these functions.  Rather, it is assumed that the	   *
*  68881's OPERR exception will be enabled and handled		   *
*  appropriately by the	operating system.  Similarly, overflow	   *
*  and underflow do not set errno to ERANGE.			   *
*								   *
*  Send bugs to Matthew Self (self@bayes.arc.nasa.gov).		   *
*								   *
\******************************************************************/

/* Dec 1991  - mw - added support for -traditional mode
 * Jul 2026  - ChatGPT/JJ - added exp2, exp2f, log2, log2f, log10f, roundf and truncf support
 * Sep 2026  - ChatGPT/JJ - added round and trunc support
 * Dec 2026  - ChatGPT/JJ - use the current FPCR rounding mode in rint(),
 *              group FPCR changes in ceil() and floor(), avoid out-of-range
 *              exponent conversions in pow(), correct IEEE-754 special
 *              cases and rounding boundaries, and scale hypot() operands.
 *              Retain GNU C89 and the existing 68881/68882 FPU interface.
 */

/*
 * ixemul note:
 *
 * <math.h> includes this file only for GCC/C++ builds where
 * __HAVE_68881__ is defined.  The functions in this file are
 * deliberately defined as static inline helpers for the 68881/68882
 * FPU path, following the original ixemul design.
 *
 * These definitions do not provide exported library symbols.  They are
 * compiled into each translation unit that includes <math.h> in the FPU
 * configuration.  This is why the matching C99/POSIX names added here
 * are not also declared as ordinary extern functions in <math.h> unless
 * a real external implementation exists in the selected math library.
 *
 * Keeping the additions as static inline definitions avoids linker-level
 * conflicts with an external libm that may also provide exp2(), log2(),
 * roundf(), truncf(), etc.  The only case to avoid is declaring the same
 * names as extern prototypes in the same preprocessor path, which would
 * conflict with these static definitions at compile time.
 *
 * The newer exp2/log2/log10f helpers below are conservative wrappers
 * around functions already implemented in this header.  In particular,
 * exp2() and log2() are expressed through exp() and log() rather than
 * using additional FPU instructions such as ftwotox/flog2, so no new
 * assembler mnemonics are required beyond those already used by the
 * original header.  round() and roundf() use the binary64 representation
 * to avoid intermediate floating-point rounding; trunc() and truncf()
 * continue to use fintrz.
 */

#ifndef _IXEMUL_MATH_68881_H_
#define _IXEMUL_MATH_68881_H_

#include <errno.h>

#if defined(__STDC__) || defined(__cplusplus)
#define _DEFUN(name, args1, args2) name ( args2 )
#define _AND ,
#define _CONST const
#else
#define _DEFUN(name, args1, args2) name args1 args2;
#define _AND ;
#define _CONST
#endif

#ifndef HUGE_VAL
#define HUGE_VAL							\
({									\
  double huge_val;							\
									\
  __asm ("fmove%.d #0x7ff0000000000000,%0"	/* Infinity */		\
	 : "=f" (huge_val)						\
	 : /* no inputs */);						\
  huge_val;								\
})
#endif

/*
 * The Amiga m68k ABI stores double as big-endian IEEE-754 binary64,
 * with 32-bit unsigned long words.  Access the representation through a
 * union (supported by GNU C), not through incompatible pointer types.
 * These private helpers need no external symbols or newer GCC built-ins.
 * Like the original header, they do not implement a complete IEC 60559
 * floating-point exception/errno policy.
 */
typedef union
{
  double value;
  unsigned long word[2];
} __ix_math_double;

enum
{
  __ix_math_finite,
  __ix_math_infinite,
  __ix_math_nan
};

enum
{
  __ix_math_noninteger,
  __ix_math_even,
  __ix_math_odd
};

__inline static int
_DEFUN(__ix_math_classify, (x),
    double x)
{
  __ix_math_double u;
  unsigned long hi;

  u.value = x;
  hi = u.word[0] & 0x7fffffffUL;
  if (hi < 0x7ff00000UL)
    return __ix_math_finite;
  if (hi == 0x7ff00000UL && u.word[1] == 0)
    return __ix_math_infinite;
  return __ix_math_nan;
}

__inline static int
_DEFUN(__ix_math_signbit, (x),
    double x)
{
  __ix_math_double u;

  u.value = x;
  return (u.word[0] & 0x80000000UL) != 0;
}

__inline static double
_DEFUN(__ix_math_signed_zero, (x),
    double x)
{
  __ix_math_double u;

  u.value = x;
  u.word[0] &= 0x80000000UL;
  u.word[1] = 0;
  return u.value;
}

__inline static double
__ix_math_infinity (void)
{
  __ix_math_double u;

  u.word[0] = 0x7ff00000UL;
  u.word[1] = 0;
  return u.value;
}

__inline static double
__ix_math_quiet_nan (void)
{
  __ix_math_double u;

  u.word[0] = 0x7ff80000UL;
  u.word[1] = 0;
  return u.value;
}

/* Classify a finite binary64 exponent as noninteger, even or odd.
 * All finite binary64 integers above the 53-bit significand range
 * are even.  No floating-to-integer conversion is necessary.
 */
__inline static int
_DEFUN(__ix_math_integer_class, (x),
    double x)
{
  __ix_math_double u;
  unsigned long hi, lo, significand, mask;
  int e, shift;

  u.value = x;
  hi = u.word[0] & 0x7fffffffUL;
  lo = u.word[1];
  e = (int)(hi >> 20) - 1023;

  if (e < 0)
    return (hi == 0 && lo == 0) ? __ix_math_even : __ix_math_noninteger;
  if (e > 52)
    return __ix_math_even;

  if (e <= 20)
    {
      shift = 20 - e;
      significand = (hi & 0x000fffffUL) | 0x00100000UL;
      mask = (1UL << shift) - 1;
      if ((significand & mask) != 0 || lo != 0)
        return __ix_math_noninteger;
      return ((significand >> shift) & 1UL)
             ? __ix_math_odd : __ix_math_even;
    }

  shift = 52 - e;
  mask = (1UL << shift) - 1;
  if ((lo & mask) != 0)
    return __ix_math_noninteger;
  return ((lo >> shift) & 1UL) ? __ix_math_odd : __ix_math_even;
}

__inline static _CONST double 
_DEFUN(sin, (x),
    double x)
{
  double value;

  __asm ("fsin%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(cos, (x),
    double x)
{
  double value;

  __asm ("fcos%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(tan, (x),
    double x)
{
  double value;

  __asm ("ftan%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(asin, (x),
    double x)
{
  double value;

  __asm ("fasin%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(acos, (x),
    double x)
{
  double value;

  __asm ("facos%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(atan, (x),
    double x)
{
  double value;

  __asm ("fatan%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(atan2, (y, x),
    double y _AND
    double x)
{
  double pi, pi_over_2, angle;
  int xc, yc;

  xc = __ix_math_classify (x);
  yc = __ix_math_classify (y);
  if (yc == __ix_math_nan)
    return y + y;
  if (xc == __ix_math_nan)
    return x + x;

  __asm ("fmovecr%.x %#0,%0"       /* extended precision pi */
         : "=f" (pi));
  __asm ("fscale%.b %#-1,%0"
         : "=f" (pi_over_2)
         : "0" (pi));

  if (y == 0.0)
    {
      if (__ix_math_signbit (x))
        return __ix_math_signbit (y) ? -pi : pi;
      return y;
    }
  if (x == 0.0)
    return y < 0.0 ? -pi_over_2 : pi_over_2;

  if (yc == __ix_math_infinite)
    {
      angle = pi_over_2;
      if (xc == __ix_math_infinite)
        angle = x < 0.0 ? pi - pi_over_2 * 0.5 : pi_over_2 * 0.5;
      return y < 0.0 ? -angle : angle;
    }
  if (xc == __ix_math_infinite)
    {
      if (x < 0.0)
        return y < 0.0 ? -pi : pi;
      return __ix_math_signed_zero (y);
    }

  /* Preserve the original finite, nonzero quadrant calculations. */
  if (x > 0.0)
    {
      if (y > 0.0)
        {
          if (x > y)
            return atan (y / x);
          return pi_over_2 - atan (x / y);
        }
      if (x > -y)
        return atan (y / x);
      return -pi_over_2 - atan (x / y);
    }

  if (y > 0.0)
    {
      if (-x > y)
        return pi + atan (y / x);
      return pi_over_2 - atan (x / y);
    }
  if (-x > -y)
    return -pi + atan (y / x);
  return -pi_over_2 - atan (x / y);
}

__inline static _CONST double 
_DEFUN(sinh, (x),
    double x)
{
  double value;

  __asm ("fsinh%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(cosh, (x),
    double x)
{
  double value;

  __asm ("fcosh%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(tanh, (x),
    double x)
{
  double value;

  __asm ("ftanh%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(atanh, (x),
    double x)
{
  double value;

  __asm ("fatanh%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(exp, (x),
    double x)
{
  double value;

  __asm ("fetox%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double
_DEFUN(exp2, (x),
    double x)
{
  return exp (x * 0.69314718055994530942);
}

__inline static _CONST float
_DEFUN(exp2f, (x),
    float x)
{
  return (float)exp2 ((double)x);
}

__inline static _CONST double 
_DEFUN(expm1, (x),
    double x)
{
  double value;

  __asm ("fetoxm1%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(log, (x),
    double x)
{
  double value;

  __asm ("flogn%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double
_DEFUN(log2, (x),
    double x)
{
  return log (x) * 1.4426950408889634074;
}

__inline static _CONST float
_DEFUN(log2f, (x),
    float x)
{
  return (float)log2 ((double)x);
}

__inline static _CONST double 
_DEFUN(log1p, (x),
    double x)
{
  double value;

  __asm ("flognp1%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(log10, (x),
    double x)
{
  double value;

  __asm ("flog10%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST float
_DEFUN(log10f, (x),
    float x)
{
  return (float)log10 ((double)x);
}

__inline static _CONST double 
_DEFUN(sqrt, (x),
    double x)
{
  double value;

  __asm ("fsqrt%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double
hypot (_CONST double x, _CONST double y)
{
  double a, b, temp;
  int xc, yc;

  xc = __ix_math_classify (x);
  yc = __ix_math_classify (y);
  if (xc == __ix_math_infinite || yc == __ix_math_infinite)
    return __ix_math_infinity ();
  if (xc == __ix_math_nan)
    return x + x;
  if (yc == __ix_math_nan)
    return y + y;

  a = x < 0.0 ? -x : x;
  b = y < 0.0 ? -y : y;
  if (a < b)
    {
      temp = a;
      a = b;
      b = temp;
    }

  if (a == 0.0)
    return 0.0;
  if (b == 0.0)
    return a;

  /* Scale before squaring to avoid avoidable intermediate overflow
     or underflow for large or small finite arguments. */
  temp = b / a;
  return a * sqrt (1.0 + temp * temp);
}

__inline static _CONST double 
_DEFUN(pow, (x, y),
    _CONST double x _AND
    _CONST double y)
{
  double a, value;
  int xc, yc, negative, yint, odd;

  xc = __ix_math_classify (x);
  yc = __ix_math_classify (y);

  /* These identities take precedence even over a NaN argument. */
  if (yc != __ix_math_nan && y == 0.0)
    return 1.0;
  if (xc != __ix_math_nan && x == 1.0)
    return 1.0;
  if (xc == __ix_math_nan)
    return x + x;
  if (yc == __ix_math_nan)
    return y + y;

  if (yc == __ix_math_infinite)
    {
      a = x < 0.0 ? -x : x;
      if (a == 1.0)
        return 1.0;
      if ((a < 1.0) == (y < 0.0))
        return __ix_math_infinity ();
      return 0.0;
    }

  negative = __ix_math_signbit (x);
  yint = negative ? __ix_math_integer_class (y) : __ix_math_even;
  odd = yint == __ix_math_odd;

  if (x == 0.0)
    {
      if (y > 0.0)
        return odd ? x : 0.0;
      else
        {
#ifdef _KERNEL
          usetup;
#endif
          errno = ERANGE;
          value = __ix_math_infinity ();
          return odd ? -value : value;
        }
    }

  if (xc == __ix_math_infinite)
    {
      if (y < 0.0)
        return odd ? __ix_math_signed_zero (x) : 0.0;
      value = __ix_math_infinity ();
      return odd ? -value : value;
    }

  if (!negative)
    return exp (y * log (x));

  if (yint == __ix_math_noninteger)
    {
#ifdef _KERNEL
      usetup;
#endif
      errno = EDOM;
      return __ix_math_quiet_nan ();
    }

  value = exp (y * log (-x));
  return odd ? -value : value;
}

__inline static _CONST double 
_DEFUN(fabs, (x),
    double x)
{
  double value;

  __asm ("fabs%.x %1,%0"
	 : "=f" (value)
	 : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(ceil, (x),
    double x)
{
  int saved, mode;
  double value;

  /* Keep the temporary FPCR change and the rounding instruction
     together.  The integer scratch outputs are early-clobbered. */
  __asm __volatile (
         "fmove%.l fpcr,%0\n\t"
         "move%.l %0,%1\n\t"
         "ori%.l %#0x30,%1\n\t"
         "fmove%.l %1,fpcr\n\t"
         "fint%.x %3,%2\n\t"
         "fmove%.l %0,fpcr"
         : "=&d" (saved), "=&d" (mode), "=f" (value)
         : "f" (x)
         : "cc");
  return value;
}

__inline static _CONST double 
_DEFUN(floor, (x),
    double x)
{
  int saved, mode;
  double value;

  __asm __volatile (
         "fmove%.l fpcr,%0\n\t"
         "move%.l %0,%1\n\t"
         "andi%.l %#0xffffffef,%1\n\t"
         "ori%.l %#0x20,%1\n\t"
         "fmove%.l %1,fpcr\n\t"
         "fint%.x %3,%2\n\t"
         "fmove%.l %0,fpcr"
         : "=&d" (saved), "=&d" (mode), "=f" (value)
         : "f" (x)
         : "cc");
  return value;
}


__inline static _CONST double
_DEFUN(round, (x),
    double x)
{
  __ix_math_double u;
  unsigned long hi, lo, mask, old;
  int e, shift;

  u.value = x;
  hi = u.word[0];
  lo = u.word[1];
  e = (int)((hi >> 20) & 0x7ffUL) - 1023;

  /* Round the magnitude in the binary64 representation, then retain
     the original sign.  This handles halfway cases independently of
     FPCR precision and rounding mode and avoids rounding x +/- 0.5. */
  if (e < 0)
    {
      u.word[0] = (hi & 0x80000000UL)
                  | (e == -1 ? 0x3ff00000UL : 0);
      u.word[1] = 0;
      return u.value;
    }

  /* Integral magnitudes, infinities and NaNs need no rounding. */
  if (e >= 52)
    return x;

  if (e < 20)
    {
      shift = 20 - e;
      mask = (1UL << shift) - 1;
      hi += 1UL << (shift - 1);
      hi &= ~mask;
      lo = 0;
    }
  else if (e == 20)
    {
      /* The rounding bit is the top bit of the low word. */
      if (lo & 0x80000000UL)
        hi++;
      lo = 0;
    }
  else
    {
      shift = 52 - e;
      mask = (1UL << shift) - 1;
      old = lo;
      lo += 1UL << (shift - 1);
      if (lo < old)
        hi++;
      lo &= ~mask;
    }

  u.word[0] = hi;
  u.word[1] = lo;
  return u.value;
}


__inline static _CONST float
_DEFUN(roundf, (x),
    float x)
{
  /* A binary32 argument and its rounded integer are exact in binary64. */
  return (float)round ((double)x);
}

__inline static _CONST double 
_DEFUN(rint, (x),
    double x)
{
  double value;

  /* FINT uses the caller's current FPCR rounding mode. */
  __asm __volatile ("fint%.x %1,%0"
         : "=f" (value)
         : "f" (x));
  return value;
}

__inline static _CONST double 
_DEFUN(fmod, (x, y),
    double x _AND
    double y)
{
  double value;

  __asm ("fmod%.x %2,%0"
	 : "=f" (value)
	 : "0" (x),
	   "f" (y));
  return value;
}

__inline static _CONST double 
_DEFUN(drem, (x, y),
    double x _AND
    double y)
{
  double value;

  __asm ("frem%.x %2,%0"
	 : "=f" (value)
	 : "0" (x),
	   "f" (y));
  return value;
}

__inline static _CONST double 
_DEFUN(scalb, (x, n),
    double x _AND
    int n)
{
  double value;

  __asm ("fscale%.l %2,%0"
	 : "=f" (value)
	 : "0" (x),
	   "dmi" (n));
  return value;
}

__inline static double 
_DEFUN(logb, (x),
    double x)
{
  double exponent;
  int xc;

  xc = __ix_math_classify (x);
  if (xc == __ix_math_nan)
    return x + x;
  if (xc == __ix_math_infinite)
    return __ix_math_infinity ();
  if (x == 0.0)
    {
#ifdef _KERNEL
      usetup;
#endif
      errno = ERANGE;
      return -__ix_math_infinity ();
    }

  __asm ("fgetexp%.x %1,%0"
         : "=f" (exponent)
         : "f" (x));
  return exponent;
}

__inline static _CONST double 
_DEFUN(ldexp, (x, n),
    double x _AND
    int n)
{
  double value;

  __asm ("fscale%.l %2,%0"
	 : "=f" (value)
	 : "0" (x),
	   "dmi" (n));
  return value;
}

__inline static double 
_DEFUN(frexp, (x, exp),
    double x _AND
    int *exp)
{
  double float_exponent;
  int int_exponent, xc;
  double mantissa;

  xc = __ix_math_classify (x);
  if (xc != __ix_math_finite || x == 0.0)
    {
      /* The exponent is unspecified for nonfinite input.  Use zero
         and never convert an infinite or NaN exponent to int. */
      *exp = 0;
      return xc == __ix_math_nan ? x + x : x;
    }

  __asm ("fgetexp%.x %1,%0"
         : "=f" (float_exponent)
         : "f" (x));
  int_exponent = (int) float_exponent;
  __asm ("fgetman%.x %1,%0"
         : "=f" (mantissa)
         : "f" (x));
  __asm ("fscale%.b %#-1,%0"
         : "=f" (mantissa)
         : "0" (mantissa));
  *exp = int_exponent + 1;
  return mantissa;
}

__inline static double 
_DEFUN(modf, (x, ip),
    double x _AND
    double *ip)
{
  double temp;
  int xc;

  xc = __ix_math_classify (x);
  if (xc == __ix_math_nan)
    {
      *ip = x + x;
      return *ip;
    }
  if (xc == __ix_math_infinite || x == 0.0)
    {
      *ip = x;
      return __ix_math_signed_zero (x);
    }

  __asm ("fintrz%.x %1,%0"
         : "=f" (temp)
         : "f" (x));
  *ip = temp;
  if (x == temp)
    return __ix_math_signed_zero (x);
  return x - temp;
}

__inline static _CONST double
_DEFUN(trunc, (x),
    double x)
{
  double value;

  __asm ("fintrz%.x %1,%0"
         : "=f" (value)
         : "f" (x));

  return value;
}


__inline static _CONST float
_DEFUN(truncf, (x),
    float x)
{
  double temp, value;

  temp = (double)x;
  __asm ("fintrz%.x %1,%0"
	 : "=f" (value)
	 : "f" (temp));

  return (float)value;
}

#undef _DEFUN
#undef _AND
#undef _CONST

#endif /* _IXEMUL_MATH_68881_H_ */
