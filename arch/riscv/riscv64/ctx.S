/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * User-mode context switch. Each ukarch_rstack_push stores one value in a
 * 16-byte slot, and the last push sits at SP.
 */

#include <uk/asm/lcpu.h>

.section .text

/* Pop the next trampoline (one 16-byte slot) after clearing GPRs. */
.global _ctx_riscv_clearregs
_ctx_riscv_clearregs:
	ld t0, 0(sp)
	addi sp, sp, 16
	li ra, 0
	li t1, 0
	li t2, 0
	li t3, 0
	li t4, 0
	li t5, 0
	li t6, 0
	li a0, 0
	li a1, 0
	li a2, 0
	li a3, 0
	li a4, 0
	li a5, 0
	li a6, 0
	li a7, 0
	li s0, 0
	li s1, 0
	li s2, 0
	li s3, 0
	li s4, 0
	li s5, 0
	li s6, 0
	li s7, 0
	li s8, 0
	li s9, 0
	li s10, 0
	li s11, 0
	jr t0

.global _ctx_riscv_call0
_ctx_riscv_call0:
	ld t0, 0(sp)
	addi sp, sp, 16
	jr t0

.global _ctx_riscv_call1
_ctx_riscv_call1:
	ld a0, 0(sp)
	ld t0, 16(sp)
	addi sp, sp, 32
	jr t0

.global _ctx_riscv_call2
_ctx_riscv_call2:
	ld a1, 0(sp)
	ld a0, 16(sp)
	ld t0, 32(sp)
	addi sp, sp, 48
	jr t0

.global _ctx_riscv_call3
_ctx_riscv_call3:
	ld a2, 0(sp)
	ld a1, 16(sp)
	ld a0, 32(sp)
	ld t0, 48(sp)
	addi sp, sp, 64
	jr t0

/*
 * a0 = previous ukarch_ctx, a1 = next ukarch_ctx.
 * IP is at offset 0, SP at offset 8.
 */
.global ukarch_ctx_switch
ukarch_ctx_switch:
	addi sp, sp, -__CALLEE_SAVED_SIZE
	sd ra, 0(sp)
	sd s0, 8(sp)
	sd s1, 16(sp)
	sd s2, 24(sp)
	sd s3, 32(sp)
	sd s4, 40(sp)
	sd s5, 48(sp)
	sd s6, 56(sp)
	sd s7, 64(sp)
	sd s8, 72(sp)
	sd s9, 80(sp)
	sd s10, 88(sp)
	sd s11, 96(sp)
	sd sp, 8(a0)
	la t0, ukarch_ctx_switch_resume
	sd t0, 0(a0)
	ld sp, 8(a1)
	ld t0, 0(a1)
	jr t0

ukarch_ctx_switch_resume:
	ld ra, 0(sp)
	ld s0, 8(sp)
	ld s1, 16(sp)
	ld s2, 24(sp)
	ld s3, 32(sp)
	ld s4, 40(sp)
	ld s5, 48(sp)
	ld s6, 56(sp)
	ld s7, 64(sp)
	ld s8, 72(sp)
	ld s9, 80(sp)
	ld s10, 88(sp)
	ld s11, 96(sp)
	addi sp, sp, __CALLEE_SAVED_SIZE
	ret
