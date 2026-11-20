/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_ESSENTIALS_H__
#error Do not include this header directly
#endif

/* User mode keeps the floating-point registers available. */
#define __no_pauth
#define __no_bti
#define __no_branch_protection
#define __isr
