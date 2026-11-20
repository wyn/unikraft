/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2025, Unikraft GmbH and The Unikraft Authors.
 * Licensed under the BSD-3-Clause License (the "License").
 * You may not use this file except in compliance with the License.
 */

#include <uk/syscall.h>

/*
 * libc clone() when syscall wrappers are emitted. musl builds with
 * UK_LIBC_SYSCALLS=0 and uses arch/riscv64/__clone.S instead. The
 * argument reorder matches that glue: fn, stack, flags, arg, ptid, tls, ctid
 * becomes flags, stack, ptid, tls, ctid.
 */
#if UK_LIBC_SYSCALLS
.global clone
clone:
	addi	sp, sp, -32
	sd	ra, 16(sp)
	sd	s0, 8(sp)
	sd	s1, 0(sp)

	mv	s0, a0
	mv	s1, a3

	mv	a0, a2
	mv	a2, a4
	mv	a3, a5
	mv	a4, a6

	call	uk_syscall_e_clone

	bnez	a0, 1f

	mv	a0, s1
	jalr	s0

	call	uk_syscall_e_exit

0:
	wfi
	j	0b

1:
	ld	s1, 0(sp)
	ld	s0, 8(sp)
	ld	ra, 16(sp)
	addi	sp, sp, 32
	ret
#endif /* UK_LIBC_SYSCALLS */
