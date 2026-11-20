/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_PLAT_PAL_ECTX_H__
#define __UK_PLAT_PAL_ECTX_H__

/* 32 double-precision registers plus fcsr, padded to 16 bytes. */
#define UK_PAL_ECTX_SIZE 272
#define UK_PAL_ECTX_ALIGN 16
#define UK_PAL_ECTX_LOAD_FNSYM pvm_ectx_load
#define UK_PAL_ECTX_STORE_FNSYM pvm_ectx_store
#define UK_PAL_ECTX_SANITIZE_FNSYM pvm_ectx_sanitize

#endif
