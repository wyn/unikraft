/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * RISC-V ELF psABI variant I. tp addresses the first byte of .tdata.
 * The TCB sits immediately below tp. There is no gap between tp and .tdata.
 */

#ifndef CONFIG_LIBCONTEXT_CLEAR_TBSS
#define CONFIG_LIBCONTEXT_CLEAR_TBSS 1
#endif

#include <string.h>

#include <uk/arch/types.h>
#include <uk/arch/tls.h>
#include <uk/assert.h>
#include <uk/essentials.h>
#include <uk/print.h>

#define TLS_AREA_ALIGN 16
#define TLS_TCB_MIN 16

#ifndef __UKARCH_TLS_HAVE_TCB__
#ifndef TCB_SIZE
#define TCB_SIZE TLS_TCB_MIN
#endif
#endif

UK_CTASSERT(TCB_SIZE >= TLS_TCB_MIN);

extern char _tls_start[], _etdata[], _tls_end[];

static __sz tls_tdata_size(void)
{
	return (__uptr)_etdata - (__uptr)_tls_start;
}

static __sz tls_tbss_size(void)
{
	return (__uptr)_tls_end - (__uptr)_etdata;
}

static __sz tls_prefix(void)
{
	return ALIGN_UP(ukarch_tls_tcb_size(), TLS_AREA_ALIGN);
}

__sz ukarch_tls_area_align(void)
{
	return TLS_AREA_ALIGN;
}

__sz ukarch_tls_tcb_size(void)
{
	return TCB_SIZE;
}

__sz ukarch_tls_area_size(void)
{
	return tls_prefix() + tls_tdata_size() + tls_tbss_size();
}

__uptr ukarch_tls_tlsp(void *tls_area)
{
	return ((__uptr)tls_area) + tls_prefix();
}

void *ukarch_tls_area_get(__uptr tlsp)
{
	return (void *)(tlsp - tls_prefix());
}

void *ukarch_tls_tcb_get(__uptr tlsp)
{
	return (void *)(tlsp - ukarch_tls_tcb_size());
}

void ukarch_tls_area_init(void *tls_area)
{
	__u8 *tdata;

	UK_ASSERT(IS_ALIGNED((__uptr)tls_area, ukarch_tls_area_align()));

#if CONFIG_UKARCH_TLS_HAVE_TCB
	ukarch_tls_tcb_init(ukarch_tls_tcb_get(ukarch_tls_tlsp(tls_area)));
#else
	memset(tls_area, 0, tls_prefix());
#endif

	tdata = (void *)ukarch_tls_tlsp(tls_area);
	memcpy(tdata, _tls_start, tls_tdata_size());
#if CONFIG_LIBCONTEXT_CLEAR_TBSS
	memset(tdata + tls_tdata_size(), 0, tls_tbss_size());
#endif
}
