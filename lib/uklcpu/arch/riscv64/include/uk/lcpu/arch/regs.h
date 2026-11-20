/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_LCPU_REGS_H__
#error "Do not include this header directly"
#endif

/* xN lives at N * 8. a0 is x10, a7 is x17, pc is past the GPR file. */
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A0 80
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A1 88
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A2 96
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A3 104
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A4 112
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A5 120
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A6 128
#define UK_LCPU_RISCV64_REGS_OFFSETOF_A7 136
#define UK_LCPU_RISCV64_REGS_OFFSETOF_TP 32
#define UK_LCPU_RISCV64_REGS_OFFSETOF_SP UK_PAL_REGS_OFFSETOF_SP
#define UK_LCPU_RISCV64_REGS_OFFSETOF_PC UK_PAL_REGS_OFFSETOF_PC

#if !__ASSEMBLY__
#define uk_lcpu_regs_get(_regs, _offset)				\
	(uk_pal_regs_get((struct uk_pal_regs *)(_regs),			\
			 UK_LCPU_RISCV64_REGS_OFFSETOF_##_offset))

#define uk_lcpu_regs_set(_regs, _offset, _val)				\
	(uk_pal_regs_set((struct uk_pal_regs *)(_regs),			\
			 UK_LCPU_RISCV64_REGS_OFFSETOF_##_offset, (_val)))
#endif
