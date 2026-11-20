/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_LCPU_H__
#error "Do not include this header directly"
#endif

#define UK_LCPU_RISCV64_SYSCTX_OFFSETOF_TLSP \
	UK_PAL_SYSCTX_OFFSETOF_TLSP

#if !__ASSEMBLY__
#define uk_lcpu_sysctx_get(_sc, _offset) \
	(uk_pal_sysctx_get((struct uk_pal_sysctx *)(_sc), \
			   UK_LCPU_RISCV64_SYSCTX_OFFSETOF_##_offset))

#define uk_lcpu_sysctx_set(_sc, _offset, _val) \
	(uk_pal_sysctx_set((struct uk_pal_sysctx *)(_sc), \
			   UK_LCPU_RISCV64_SYSCTX_OFFSETOF_##_offset, \
			   (_val)))
#endif
