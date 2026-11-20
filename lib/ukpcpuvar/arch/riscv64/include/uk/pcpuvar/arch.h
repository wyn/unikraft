/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_PCPUVAR_H__
#error "Do not include this header directly"
#endif

/*
 * One user-mode hart. The per-CPU section in the ELF is the live copy,
 * so the variable's own address is the current CPU's copy.
 */

#if !__ASSEMBLY__

#define __uk_pcpuvar_arch_current_get(_sym) (_sym)

#define __uk_pcpuvar_arch_current_set(_sym, _val) \
	do { \
		(_sym) = (_val); \
	} while (0)

#define __uk_pcpuvar_arch_current_member_get(_sym, _member) \
	((_sym)._member)

#define __uk_pcpuvar_arch_current_member_set(_sym, _member, _val) \
	do { \
		(_sym)._member = (_val); \
	} while (0)

#define __uk_pcpuvar_arch_current_ptr_get(_sym) (&(_sym))

#endif
