/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2024, Unikraft GmbH and The Unikraft Authors.
 * Licensed under the BSD-3-Clause License (the "License").
 * You may not use this file except in compliance with the License.
 */

#include <uk/arch/ctx.h>
#include <uk/essentials.h>
#include <uk/lcpu.h>

extern unsigned long uk_exec_tls;

void execve_arch_execenv_init(struct ukarch_execenv *execenv_new,
			      struct ukarch_execenv *execenv,
			      __uptr ip, __uptr sp)
{
	UK_ASSERT(execenv_new);
	UK_ASSERT(execenv);
	UK_ASSERT(ip);
	UK_ASSERT(sp);
	UK_ASSERT(IS_ALIGNED(sp, UKARCH_SP_ALIGN));

	uk_lcpu_regs_set(execenv_new->regs, PC, ip);
	uk_lcpu_regs_set(execenv_new->regs, SP, sp);

	/* execenv_load applies fscsr from this buffer. A fresh allocation
	 * holds heap garbage, and an illegal rounding mode traps before
	 * the new program runs.
	 */
	uk_lcpu_ectx_sanitize((struct uk_lcpu_ectx *)execenv_new->ectx);

	/* Copy the current sysctx to avoid ending up with undefined values
	 * that trigger alignment errors (e.g. TLS pointer).
	 */
	uk_lcpu_sysctx_store((struct uk_lcpu_sysctx *)execenv_new->sysctx);
	uk_exec_tls = uk_lcpu_sysctx_get((struct uk_lcpu_sysctx *)
					 execenv_new->sysctx, TLSP);
	uk_lcpu_regs_set(execenv_new->regs, TP, uk_exec_tls);
}
