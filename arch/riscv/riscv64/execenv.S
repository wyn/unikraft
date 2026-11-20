/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Restore a user-mode execenv and jump to its saved PC.
 * Register file: xN at offset N*8, PC at offset 256.
 * Layout of the execenv matches uk/arch/ctx.h.
 */

.section .text

.global ukarch_execenv_load
ukarch_execenv_load:
	addi sp, sp, -16
	sd ra, 8(sp)
	sd s0, 0(sp)
	mv s0, a0

	/* sysctx follows the register file (UK_LCPU_REGS_SIZE == 272). */
	addi a0, s0, 272
	call pvm_sysctx_load
	/* ectx follows a 16-byte sysctx. */
	addi a0, s0, 288
	call pvm_ectx_load

	ld ra, 8(s0)
	ld sp, 16(s0)
	ld gp, 24(s0)
	ld tp, 32(s0)
	ld t6, 256(s0)
	ld t0, 40(s0)
	ld t1, 48(s0)
	ld t2, 56(s0)
	ld s1, 72(s0)
	ld a0, 80(s0)
	ld a1, 88(s0)
	ld a2, 96(s0)
	ld a3, 104(s0)
	ld a4, 112(s0)
	ld a5, 120(s0)
	ld a6, 128(s0)
	ld a7, 136(s0)
	ld s2, 144(s0)
	ld s3, 152(s0)
	ld s4, 160(s0)
	ld s5, 168(s0)
	ld s6, 176(s0)
	ld s7, 184(s0)
	ld s8, 192(s0)
	ld s9, 200(s0)
	ld s10, 208(s0)
	ld s11, 216(s0)
	ld t3, 224(s0)
	ld t4, 232(s0)
	ld t5, 240(s0)
	ld s0, 64(s0)
	jr t6
