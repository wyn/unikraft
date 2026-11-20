/* SPDX-License-Identifier: BSD-2-Clause */
#include <uk/essentials.h>
#include <uk/lcpu.h>

#ifndef __UKARCH_CTX_H__
#error Do not include this header directly
#endif

#define UKARCH_SP_ALIGN		16
#define UKARCH_SP_ALIGN_MASK	(UKARCH_SP_ALIGN - 1)

#define UKARCH_AUXSP_ALIGN	UK_LCPU_ECTX_ALIGN
#define UKARCH_AUXSP_ALIGN_MASK	(UKARCH_AUXSP_ALIGN - 1)

#if !__ASSEMBLY__
/*
 * Each push subtracts a 16-byte slot. ctx.S pops with that stride.
 */
#define ukarch_rstack_push(sp, value)			\
	({						\
		unsigned long __sp__ = (sp);		\
		__sp__ -= ALIGN_UP(sizeof(value),	\
				  UKARCH_SP_ALIGN);	\
		*((typeof(value) *) __sp__) = (value);	\
		__sp__;					\
	})

#define ukarch_rstack_push_packed(sp, value)		\
	({						\
		unsigned long __sp__ = (sp);		\
		__sp__ -= sizeof(value);		\
		*((typeof(value) *) __sp__) = (value);	\
		__sp__;					\
	})

#define ukarch_gen_sp(base, len)					\
	({								\
		unsigned long __sp__ = (unsigned long) (base)		\
			+ (unsigned long) (len);			\
		__sp__ &= ~((unsigned long) UKARCH_SP_ALIGN_MASK);	\
		__sp__;							\
	})
#endif
