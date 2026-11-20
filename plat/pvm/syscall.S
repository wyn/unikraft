/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * pvm_syscall(nr, a, b, c, d, e, f) -> ecall with nr in a7 and args in a0-a5.
 */
.section .text
.global pvm_syscall
pvm_syscall:
	mv t0, a0
	mv a0, a1
	mv a1, a2
	mv a2, a3
	mv a3, a4
	mv a4, a5
	mv a5, a6
	mv a7, t0
	ecall
	ret

/*
 * pvm_sbi(a0, a1, a2, a3, a4, a5, a6, a7) -> ecall.
 * The arguments are already in a0-a7.
 */
.global pvm_sbi
pvm_sbi:
	ecall
	ret

/*
 * Linux ecall from a program Unikraft loaded. The host arrives here with
 * a7 = syscall number, a0-a5 = arguments, and ra = the instruction after
 * the ecall. A loaded libc sets tp to its own TCB, so restore the Unikraft
 * TLS for the call when an exec is in progress.
 *
 * Linux restores every general register except a0. musl's ecall clobber
 * list is only a0, so a raw brk keeps the malloc context in t1 and the
 * requested break in t5. Spill those registers around uk_syscall6_r.
 */
.global pvm_linux_ecall
pvm_linux_ecall:
	addi	sp, sp, -128
	sd	ra, 0(sp)
	sd	tp, 8(sp)
	sd	t0, 16(sp)
	sd	t1, 24(sp)
	sd	t2, 32(sp)
	sd	t3, 40(sp)
	sd	t4, 48(sp)
	sd	t5, 56(sp)
	sd	t6, 64(sp)
	sd	a1, 72(sp)
	sd	a2, 80(sp)
	sd	a3, 88(sp)
	sd	a4, 96(sp)
	sd	a5, 104(sp)
	sd	a6, 112(sp)
	sd	a7, 120(sp)
	la	t0, uk_exec_tls
	ld	t0, 0(t0)
	beqz	t0, 1f
	mv	tp, t0
1:
	mv	t0, a0
	mv	a0, a7
	mv	t1, a1
	mv	a1, t0
	mv	t0, a2
	mv	a2, t1
	mv	t1, a3
	mv	a3, t0
	mv	t0, a4
	mv	a4, t1
	mv	t1, a5
	mv	a5, t0
	mv	a6, t1
	call	uk_syscall6_r
	ld	ra, 0(sp)
	ld	tp, 8(sp)
	ld	t0, 16(sp)
	ld	t1, 24(sp)
	ld	t2, 32(sp)
	ld	t3, 40(sp)
	ld	t4, 48(sp)
	ld	t5, 56(sp)
	ld	t6, 64(sp)
	ld	a1, 72(sp)
	ld	a2, 80(sp)
	ld	a3, 88(sp)
	ld	a4, 96(sp)
	ld	a5, 104(sp)
	ld	a6, 112(sp)
	ld	a7, 120(sp)
	addi	sp, sp, 128
	ret
