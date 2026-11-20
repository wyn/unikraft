/* SPDX-License-Identifier: MIT */
#ifndef __UKARCH_TYPES_H__
#error Do not include this header directly
#endif

#ifndef __ASSEMBLY__
struct __pte { unsigned long pte; };
#define npte(x) ((struct __pte) { (x) })
#define _WORD ".quad"
#else
#define _WORD .quad
#endif
