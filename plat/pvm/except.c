/* SPDX-License-Identifier: BSD-3-Clause */
#include <uk/arch/types.h>
#include <uk/essentials.h>
#include <uk/lcpu.h>

static int pvm_irqs_off = 1;

__isr const char *
uk_pal_except_err_ctx_get_str(const struct uk_pal_except_err_ctx *ctx)
{
	(void)ctx;
	return "pvm";
}

__isr void uk_pal_except_err_ctx_set_str(struct uk_pal_except_err_ctx *ctx,
					 const char *str)
{
	(void)ctx;
	(void)str;
}

__isr int
uk_pal_except_err_ctx_get_handler_err(const struct uk_pal_except_err_ctx *ctx)
{
	(void)ctx;
	return 0;
}

__isr void
uk_pal_except_err_ctx_set_handler_err(struct uk_pal_except_err_ctx *ctx,
				      int handler_err)
{
	(void)ctx;
	(void)handler_err;
}

__isr struct uk_pal_regs *
uk_pal_except_err_ctx_get_regs(const struct uk_pal_except_err_ctx *ctx)
{
	(void)ctx;
	return __NULL;
}

__isr void uk_pal_except_err_ctx_set_regs(struct uk_pal_except_err_ctx *ctx,
					  struct uk_pal_regs *regs)
{
	(void)ctx;
	(void)regs;
}

__isr __u64
uk_pal_except_err_ctx_get_fault_addr(const struct uk_pal_except_err_ctx *ctx)
{
	(void)ctx;
	return 0;
}

__isr void
uk_pal_except_err_ctx_set_fault_addr(struct uk_pal_except_err_ctx *ctx,
				     __u64 fault_addr)
{
	(void)ctx;
	(void)fault_addr;
}

__isr struct uk_pal_regs *
uk_pal_except_irq_ctx_get_regs(const struct uk_pal_except_irq_ctx *ctx)
{
	(void)ctx;
	return __NULL;
}

__isr void uk_pal_except_irq_ctx_set_regs(struct uk_pal_except_irq_ctx *ctx,
					  struct uk_pal_regs *regs)
{
	(void)ctx;
	(void)regs;
}

__isr __u64
uk_pal_except_irq_ctx_get_irq(const struct uk_pal_except_irq_ctx *ctx)
{
	(void)ctx;
	return 0;
}

__isr void uk_pal_except_irq_ctx_set_irq(struct uk_pal_except_irq_ctx *ctx,
					 __u32 irq)
{
	(void)ctx;
	(void)irq;
}

__isr void uk_pal_except_push_nested(void)
{
}

__isr void uk_pal_except_pop_nested(void)
{
}

__isr void uk_pal_disable_irq(void)
{
	pvm_irqs_off = 1;
}

__isr void uk_pal_enable_irq(void)
{
	pvm_irqs_off = 0;
}

__isr int uk_pal_irqs_disabled(void)
{
	return pvm_irqs_off;
}

__isr void uk_pal_irqs_handle_pending(void)
{
}

__isr void uk_pal_restore_irqf(unsigned long flags)
{
	pvm_irqs_off = flags ? 1 : 0;
}

__isr unsigned long uk_pal_save_irqf(void)
{
	unsigned long flags = pvm_irqs_off;

	pvm_irqs_off = 1;
	return flags;
}

__isr __uptr uk_pal_except_get_except_stack_base(void)
{
	return 0;
}

__isr int uk_pal_except_init(void)
{
	return 0;
}

__isr __u64 uk_pal_regs_get(const struct uk_pal_regs *regs, __sz offset)
{
	return *(__u64 *)((const char *)regs + offset);
}

__isr void uk_pal_regs_set(struct uk_pal_regs *regs, __sz offset, __u64 val)
{
	*(__u64 *)((char *)regs + offset) = val;
}
