/* SPDX-License-Identifier: BSD-3-Clause */
/* Copyright (c) 2023, Unikraft GmbH and The Unikraft Authors.
 * Licensed under the BSD-3-Clause License (the "License").
 * You may not use this file except in compliance with the License.
 */

#include <string.h>
#include <uk/process.h>
#include <uk/arch/ctx.h>
#include <uk/lcpu.h>

void clone_setup_child_ctx(struct ukarch_execenv *pexecenv,
			   struct uk_thread *child, __uptr sp)
{
	struct ukarch_execenv *cexecenv;
	struct ukarch_auxspcb *auxspcb;
	__uptr auxsp_pos;
	__u64 tlsp;

	UK_ASSERT(pexecenv);
	UK_ASSERT(child);
	UK_ASSERT(sp);

	auxspcb = ukarch_auxsp_get_cb(child->auxsp);
	UK_ASSERT(auxspcb);

	auxsp_pos = ukarch_auxspcb_get_curr_fp(auxspcb);
	UK_ASSERT(auxsp_pos);

	/* Child resumes from a copy of the parent's execenv, with a0
	 * cleared so clone returns 0 in the child.
	 */
	auxsp_pos = ALIGN_DOWN(auxsp_pos, UKARCH_EXECENV_END_ALIGN);
	auxsp_pos -= UKARCH_EXECENV_SIZE;

	cexecenv = (struct ukarch_execenv *)auxsp_pos;
	*cexecenv = *pexecenv;

	uk_lcpu_regs_set(cexecenv->regs, A0, 0x0);
	uk_lcpu_regs_set(cexecenv->regs, SP, sp);

	if (!child->tlsp)
		tlsp = uk_lcpu_sysctx_get(pexecenv->sysctx, TLSP);
	else
		tlsp = child->tlsp;

	/* execenv_load applies sysctx, then reloads tp from the register
	 * file. Keep them the same so a vfork child runs on the Unikraft
	 * TLS that holds its duplicated file-descriptor table.
	 */
	uk_lcpu_sysctx_set(cexecenv->sysctx, TLSP, tlsp);
	uk_lcpu_regs_set(cexecenv->regs, TP, tlsp);

	ukarch_ctx_init_entry1(&child->ctx,
			       auxsp_pos,
			       1,
			       (ukarch_ctx_entry1)&ukarch_execenv_load,
			       auxsp_pos);
}
