/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_ARCH_UTIL_H__
#define __UK_ARCH_UTIL_H__

#include <uk/arch/types.h>
#include <uk/essentials.h>

#ifdef __cplusplus
extern "C" {
#endif

#if !__ASSEMBLY__

static inline void uk_arch_riscv64_mb(void)
{
	__asm__ __volatile__("fence" ::: "memory");
}

static inline void uk_arch_riscv64_rmb(void)
{
	__asm__ __volatile__("fence ir, ir" ::: "memory");
}

static inline void uk_arch_riscv64_wmb(void)
{
	__asm__ __volatile__("fence ow, ow" ::: "memory");
}

static inline __u64 uk_arch_riscv64_read_sp(void)
{
	__u64 sp;

	__asm__ __volatile__("mv %0, sp" : "=r"(sp));
	return sp;
}

static inline void uk_arch_riscv64_spinwait(void)
{
	__asm__ __volatile__("nop");
}

static inline void __noreturn uk_arch_riscv64_jump_to(__u64 sp, __u64 entry)
{
	__asm__ __volatile__(
		"mv sp, %0\n"
		"jr %1\n"
		:
		: "r"(sp), "r"(entry));
	__builtin_unreachable();
}

static inline void __noreturn
uk_arch_riscv64_jump_to_with_arg(__u64 sp, __u64 entry, __u64 arg)
{
	__asm__ __volatile__(
		"mv sp, %0\n"
		"mv a0, %2\n"
		"jr %1\n"
		:
		: "r"(sp), "r"(entry), "r"(arg));
	__builtin_unreachable();
}

static inline void uk_arch_riscv64_halt(void)
{
	__asm__ __volatile__("nop");
}

#endif

#ifdef __cplusplus
}
#endif
#endif
