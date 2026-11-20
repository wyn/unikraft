/* SPDX-License-Identifier: BSD-3-Clause */
.section .text

.macro pvm_fsd_all op
	.set _pvm_off, 0
	.irp _pvm_r,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
		\op f\_pvm_r, _pvm_off(a0)
		.set _pvm_off, _pvm_off + 8
	.endr
.endm

.global pvm_ectx_store
pvm_ectx_store:
	pvm_fsd_all fsd
	frcsr t0
	sd t0, 256(a0)
	ret

.global pvm_ectx_load
pvm_ectx_load:
	pvm_fsd_all fld
	ld t0, 256(a0)
	fscsr t0
	ret

.global pvm_ectx_sanitize
pvm_ectx_sanitize:
	li t0, 272
1:
	beqz t0, 2f
	addi t0, t0, -8
	add t1, a0, t0
	sd zero, (t1)
	j 1b
2:
	ret
