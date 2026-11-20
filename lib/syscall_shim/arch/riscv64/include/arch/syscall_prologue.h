/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_SYSCALL_H__
#error Do not include this header directly
#endif

/*
 * Execenv syscalls switch onto the current thread's auxiliary stack before
 * the handler runs. vfork then blocks the parent there, and the child
 * resumes on the saved user stack. Sharing that stack with the blocked
 * parent overwrites the yield frame, so the parent never runs again.
 *
 * Register file: xN at N*8, PC at 256. uk_syscall6_* pass the syscall
 * number in a0 and the six arguments in a1-a6; those are rotated into
 * a7 and a0-a5 before the handler reads the execenv.
 */
#if !__ASSEMBLY__

#define PVM_SECOND(a, b, ...) b
#define PVM_PROBE() ~, 1
#define PVM_IS_PROBE(...) PVM_SECOND(__VA_ARGS__, 0)

#define PVM_DISPATCH_uk_syscall6_r PVM_PROBE()
#define PVM_DISPATCH_uk_syscall6_do PVM_PROBE()
#define PVM_IS_DISPATCH(pname) PVM_IS_PROBE(PVM_DISPATCH_##pname)

#define PVM_EXECENV_SHUFFLE_0()
#define PVM_EXECENV_SHUFFLE_1()						\
	"ld t1, 80(sp)\n\t"						\
	"sd t1, 136(sp)\n\t"						\
	"ld t1, 88(sp)\n\t"						\
	"sd t1, 80(sp)\n\t"						\
	"ld t1, 96(sp)\n\t"						\
	"sd t1, 88(sp)\n\t"						\
	"ld t1, 104(sp)\n\t"						\
	"sd t1, 96(sp)\n\t"						\
	"ld t1, 112(sp)\n\t"						\
	"sd t1, 104(sp)\n\t"						\
	"ld t1, 120(sp)\n\t"						\
	"sd t1, 112(sp)\n\t"						\
	"ld t1, 128(sp)\n\t"						\
	"sd t1, 120(sp)\n\t"

#define PVM_EXECENV_SHUFFLE(kind)					\
	UK_CONCAT(PVM_EXECENV_SHUFFLE_, kind)()

#define UK_SYSCALL_EXECENV_PROLOGUE_DEFINE(pname, fname, x, ...)	\
	long __used							\
	pname(UK_ARG_MAPx(x, UK_S_ARG_LONG_MAYBE_UNUSED, __VA_ARGS__));	\
	__asm__(							\
		".section .text\n\t"					\
		".global " STRINGIFY(pname) "\n\t"			\
		".p2align 2\n\t"					\
		STRINGIFY(pname) ":\n\t"				\
		"addi sp, sp, -16\n\t"					\
		"sd t0, 0(sp)\n\t"					\
		"sd t1, 8(sp)\n\t"					\
		"la t0, pvm_auxsp\n\t"					\
		"ld t0, 0(t0)\n\t"					\
		"li t1, " STRINGIFY(UKARCH_AUXSPCB_SIZE) "\n\t"		\
		"sub t0, t0, t1\n\t"					\
		"ld t0, 0(t0)\n\t"					\
		"li t1, " STRINGIFY(UKARCH_EXECENV_SIZE) "\n\t"		\
		"sub t0, t0, t1\n\t"					\
		"addi t1, sp, 16\n\t"					\
		"sd t1, 16(t0)\n\t"					\
		"ld t1, 0(sp)\n\t"					\
		"sd t1, 40(t0)\n\t"					\
		"ld t1, 8(sp)\n\t"					\
		"sd t1, 48(t0)\n\t"					\
		"sd zero, 0(t0)\n\t"					\
		"sd ra, 8(t0)\n\t"					\
		"sd gp, 24(t0)\n\t"					\
		"sd tp, 32(t0)\n\t"					\
		"sd t2, 56(t0)\n\t"					\
		"sd s0, 64(t0)\n\t"					\
		"sd s1, 72(t0)\n\t"					\
		"sd a0, 80(t0)\n\t"					\
		"sd a1, 88(t0)\n\t"					\
		"sd a2, 96(t0)\n\t"					\
		"sd a3, 104(t0)\n\t"					\
		"sd a4, 112(t0)\n\t"					\
		"sd a5, 120(t0)\n\t"					\
		"sd a6, 128(t0)\n\t"					\
		"sd a7, 136(t0)\n\t"					\
		"sd s2, 144(t0)\n\t"					\
		"sd s3, 152(t0)\n\t"					\
		"sd s4, 160(t0)\n\t"					\
		"sd s5, 168(t0)\n\t"					\
		"sd s6, 176(t0)\n\t"					\
		"sd s7, 184(t0)\n\t"					\
		"sd s8, 192(t0)\n\t"					\
		"sd s9, 200(t0)\n\t"					\
		"sd s10, 208(t0)\n\t"					\
		"sd s11, 216(t0)\n\t"					\
		"sd t3, 224(t0)\n\t"					\
		"sd t4, 232(t0)\n\t"					\
		"sd t5, 240(t0)\n\t"					\
		"sd t6, 248(t0)\n\t"					\
		"sd ra, 256(t0)\n\t"					\
		"mv sp, t0\n\t"						\
		PVM_EXECENV_SHUFFLE(PVM_IS_DISPATCH(pname))		\
		"addi a0, sp, " STRINGIFY(UK_LCPU_REGS_SIZE +		\
					  UK_LCPU_SYSCTX_SIZE) "\n\t"	\
		"call " STRINGIFY(UK_LCPU_ECTX_STORE_FNSYM) "\n\t"	\
		"addi a0, sp, " STRINGIFY(UK_LCPU_REGS_SIZE) "\n\t"	\
		"call " STRINGIFY(UK_LCPU_SYSCTX_STORE_FNSYM) "\n\t"	\
		"mv a0, sp\n\t"						\
		"call " STRINGIFY(fname) "\n\t"				\
		"ld ra, 8(sp)\n\t"					\
		"ld gp, 24(sp)\n\t"					\
		"ld tp, 32(sp)\n\t"					\
		"ld s0, 64(sp)\n\t"					\
		"ld s1, 72(sp)\n\t"					\
		"ld s2, 144(sp)\n\t"					\
		"ld s3, 152(sp)\n\t"					\
		"ld s4, 160(sp)\n\t"					\
		"ld s5, 168(sp)\n\t"					\
		"ld s6, 176(sp)\n\t"					\
		"ld s7, 184(sp)\n\t"					\
		"ld s8, 192(sp)\n\t"					\
		"ld s9, 200(sp)\n\t"					\
		"ld s10, 208(sp)\n\t"					\
		"ld s11, 216(sp)\n\t"					\
		"ld t1, 16(sp)\n\t"					\
		"mv sp, t1\n\t"						\
		"ret\n\t"						\
	);

#endif /* !__ASSEMBLY__ */
