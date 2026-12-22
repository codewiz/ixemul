/*
 *  This file is part of ixemul.library for the Amiga.
 *  Copyright (C) 1991, 1992  Markus M. Wild
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public
 *  License as published by the Free Software Foundation; either
 *  version 2 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this library; if not, write to the Free
 *  Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 *  setrlimit.c,v 1.1.1.1 1994/04/04 04:30:34 amiga Exp
 *
 *  setrlimit.c,v
 * Revision 1.1.1.1  1994/04/04  04:30:34  amiga
 * Initial CVS check in.
 *
 *  Revision 1.1  1992/05/14  19:55:40  mwild
 *  Initial revision
 *
 * Revision 1.1.1.4  2026/12/21  Bernie Innocenti / ChatGPT modifications (JJ)
 *
 * Store per-process resource limits for getrlimit() (PR #8).
 * Reject negative limits and a soft limit greater than the hard limit.
 * Preserve the existing ABI; stored limits are not enforced.
 *
 * Revision 1.1.1.3  2026/12/14  Bernie Innocenti
 *
 * Match the setrlimit() definition with its const-qualified
 * declaration in sys/resource.h. Preserve existing behavior.
 *
 * Revision 1.1.1.2  2026/06/16  JJ/ChatGPT
 *
 * Updated setrlimit() resource validation to match the complete
 * RLIMIT_* range defined by RLIM_NLIMITS.
 *
 * - Accept all resource identifiers exported by <sys/resource.h>.
 * - Preserve the historical no-op behavior: after validation,
 *   setrlimit() still returns success without changing limits.
 *
 * ABI unchanged.
 */

#define _KERNEL
#include "ixemul.h"
#include "kprintf.h"

#include <sys/time.h>
#include <sys/resource.h>

/* Store resource limits for getrlimit(). AmigaOS does not enforce
 * these stored limits. */

int
setrlimit(int resource, const struct rlimit *rlp)
{
  usetup;

  if (!rlp || resource < 0 || resource >= RLIM_NLIMITS
      || rlp->rlim_cur < 0 || rlp->rlim_cur > rlp->rlim_max)
    {
      errno = EINVAL;
      KPRINTF (("&errno = %lx, errno = %ld\n", &errno, errno));
      return -1;
    }

  u.u_rlimit[resource] = *rlp;
  return 0;
}
