/* SPDX-License-Identifier: BSD-3-Clause */
#include <uk/arch/types.h>
#include <uk/essentials.h>
#include <uk/lcpu.h>
#include <uk/pal/ectx.h>
#include <uk/pal/sysctx.h>

void pvm_ectx_store(void *state);
void pvm_ectx_load(void *state);
void pvm_ectx_sanitize(void *state);

__isr void uk_pal_ectx_sanitize(struct uk_pal_ectx *state)
{
	pvm_ectx_sanitize(state);
}

void uk_pal_ectx_init(struct uk_pal_ectx *state)
{
	pvm_ectx_sanitize(state);
}

__isr void uk_pal_ectx_store(struct uk_pal_ectx *state)
{
	pvm_ectx_store(state);
}

__isr void uk_pal_ectx_load(struct uk_pal_ectx *state)
{
	pvm_ectx_load(state);
}

UK_CTASSERT(UK_LCPU_REGS_SIZE == 272);
UK_CTASSERT(UK_LCPU_SYSCTX_SIZE == 16);
UK_CTASSERT(UK_LCPU_ECTX_SIZE == 272);

struct pvm_sysctx {
	__u64 tlsp;
};

void pvm_sysctx_store(struct uk_pal_sysctx *sysctx)
{
	struct pvm_sysctx *sc = (struct pvm_sysctx *)sysctx;

	sc->tlsp = uk_pal_tlsp_get();
}

void pvm_sysctx_load(struct uk_pal_sysctx *sysctx)
{
	struct pvm_sysctx *sc = (struct pvm_sysctx *)sysctx;

	uk_pal_tlsp_set(sc->tlsp);
}

__isr __u64 uk_pal_sysctx_get(const struct uk_pal_sysctx *sysctx, __sz offset)
{
	return *(__u64 *)((const char *)sysctx + offset);
}

__isr void uk_pal_sysctx_set(struct uk_pal_sysctx *sysctx, __sz offset,
			     __u64 val)
{
	*(__u64 *)((char *)sysctx + offset) = val;
}

__isr void uk_pal_sysctx_store(struct uk_pal_sysctx *sysctx)
{
	pvm_sysctx_store(sysctx);
}

__isr void uk_pal_sysctx_load(struct uk_pal_sysctx *sysctx)
{
	pvm_sysctx_load(sysctx);
}

__isr __uptr uk_pal_tlsp_get(void)
{
	__uptr tp;

	__asm__ __volatile__("mv %0, tp" : "=r"(tp));
	return tp;
}

__isr void uk_pal_tlsp_set(__uptr tlsp)
{
	__asm__ __volatile__("mv tp, %0" :: "r"(tlsp));
}
