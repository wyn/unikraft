/* SPDX-License-Identifier: BSD-3-Clause */
.section .text.boot
.global _libpvmplat_entry
_libpvmplat_entry:
	call pvm_entry
1:
	j 1b
