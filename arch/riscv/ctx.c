/* SPDX-License-Identifier: BSD-3-Clause */
#include <uk/config.h>
#include <uk/arch/ctx.h>
#include <uk/lcpu.h>
#if CONFIG_LIBUKDEBUG
#include <uk/assert.h>
#include <uk/print.h>
#include <uk/isr/string.h>
#else
#define UK_ASSERT(...) do {} while (0)
#define uk_pr_debug(...) do {} while (0)
#endif

void _ctx_riscv_clearregs(void);
void _ctx_riscv_call0(void);
void _ctx_riscv_call1(void);
void _ctx_riscv_call2(void);
void _ctx_riscv_call3(void);

void ukarch_ctx_init(struct ukarch_ctx *ctx, __uptr sp, int keep_regs,
		     __uptr ip)
{
	__uptr _sp;

	UK_ASSERT(ctx);
	UK_ASSERT(sp);
	UK_ASSERT(ip);
	UK_ASSERT(!keep_regs && sp);

	_sp = ukarch_rstack_push(sp, (long)ip);
	if (keep_regs)
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_call0);
	else {
		_sp = ukarch_rstack_push(_sp, (long)_ctx_riscv_call0);
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_clearregs);
	}
}

void ukarch_ctx_init_entry0(struct ukarch_ctx *ctx, __uptr sp, int keep_regs,
			    ukarch_ctx_entry0 entry)
{
	__uptr _sp;

	UK_ASSERT(ctx);
	UK_ASSERT(sp);
	UK_ASSERT(entry);
	UK_ASSERT(!(sp & UKARCH_SP_ALIGN_MASK));

	_sp = ukarch_rstack_push(sp, (long)entry);
	if (keep_regs)
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_call0);
	else {
		_sp = ukarch_rstack_push(_sp, (long)_ctx_riscv_call0);
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_clearregs);
	}
}

void ukarch_ctx_init_entry1(struct ukarch_ctx *ctx, __uptr sp, int keep_regs,
			    ukarch_ctx_entry1 entry, long arg)
{
	__uptr _sp;

	UK_ASSERT(ctx);
	UK_ASSERT(sp);
	UK_ASSERT(entry);
	UK_ASSERT(!(sp & UKARCH_SP_ALIGN_MASK));

	_sp = ukarch_rstack_push(sp, (long)entry);
	_sp = ukarch_rstack_push(_sp, arg);
	if (keep_regs)
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_call1);
	else {
		_sp = ukarch_rstack_push(_sp, (long)_ctx_riscv_call1);
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_clearregs);
	}
}

void ukarch_ctx_init_entry2(struct ukarch_ctx *ctx, __uptr sp, int keep_regs,
			    ukarch_ctx_entry2 entry, long arg0, long arg1)
{
	__uptr _sp;

	UK_ASSERT(ctx);
	UK_ASSERT(sp);
	UK_ASSERT(entry);
	UK_ASSERT(!(sp & UKARCH_SP_ALIGN_MASK));

	_sp = ukarch_rstack_push(sp, (long)entry);
	_sp = ukarch_rstack_push(_sp, arg0);
	_sp = ukarch_rstack_push(_sp, arg1);
	if (keep_regs)
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_call2);
	else {
		_sp = ukarch_rstack_push(_sp, (long)_ctx_riscv_call2);
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_clearregs);
	}
}

void ukarch_ctx_init_entry3(struct ukarch_ctx *ctx, __uptr sp, int keep_regs,
			    ukarch_ctx_entry3 entry, long arg0, long arg1,
			    long arg2)
{
	__uptr _sp;

	UK_ASSERT(ctx);
	UK_ASSERT(sp);
	UK_ASSERT(entry);
	UK_ASSERT(!(sp & UKARCH_SP_ALIGN_MASK));

	_sp = ukarch_rstack_push(sp, (long)entry);
	_sp = ukarch_rstack_push(_sp, arg0);
	_sp = ukarch_rstack_push(_sp, arg1);
	_sp = ukarch_rstack_push(_sp, arg2);
	if (keep_regs)
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_call3);
	else {
		_sp = ukarch_rstack_push(_sp, (long)_ctx_riscv_call3);
		ukarch_ctx_init_bare(ctx, _sp, (long)_ctx_riscv_clearregs);
	}
}

static void ehtrampo_dispatcher(struct ukarch_execenv *ee,
				ukarch_ehtrampo_entry entry, long arg)
{
	UK_ASSERT(ee);
	(*entry)(ee, arg);
	ukarch_execenv_load((long)ee);
}

void ukarch_ctx_init_ehtrampo(struct ukarch_ctx *ctx, struct uk_lcpu_regs *r,
			      __uptr sp, ukarch_ehtrampo_entry entry, long arg)
{
	struct ukarch_execenv *ee;

	UK_ASSERT(ctx);
	UK_ASSERT(r);
	UK_ASSERT(sp);
	UK_ASSERT(entry);
	UK_ASSERT(IS_ALIGNED(sp, UKARCH_EXECENV_END_ALIGN));

	sp -= ALIGN_UP(sizeof(*ee), UKARCH_EXECENV_END_ALIGN);
	ee = (struct ukarch_execenv *)sp;

	uk_lcpu_ectx_sanitize((struct uk_lcpu_ectx *)&ee->ectx);
	uk_lcpu_ectx_store((struct uk_lcpu_ectx *)&ee->ectx);
	uk_lcpu_sysctx_store((struct uk_lcpu_sysctx *)&ee->sysctx);
	memcpy_isr(ee->regs, r, UK_LCPU_REGS_SIZE);

	sp = ukarch_rstack_push(sp, (long)ehtrampo_dispatcher);
	sp = ukarch_rstack_push(sp, (long)ee);
	sp = ukarch_rstack_push(sp, (long)entry);
	sp = ukarch_rstack_push(sp, (long)arg);
	ukarch_ctx_init_bare(ctx, sp, (long)_ctx_riscv_call3);
}

void ukarch_ctx_jump(struct ukarch_ctx *ctx)
{
	UK_ASSERT(ctx);
	__asm__ __volatile__(
		"mv sp, %0\n"
		"jr %1\n"
		:
		: "r"(ctx->sp), "r"(ctx->ip));
	__builtin_unreachable();
}
