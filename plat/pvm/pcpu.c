/* SPDX-License-Identifier: BSD-3-Clause */
#include <uk/arch/types.h>
#include <uk/pcpuvar.h>

__uk_pcpuvar __uptr pvm_auxsp;
__uk_pcpuvar __uptr pvm_sentry;
__uk_pcpuvar __uptr pvm_sstackp;
__uk_pcpuvar __uptr pvm_sarg;

void uk_pal_set_auxsp(__uptr auxsp)
{
	uk_pcpuvar_current_set(pvm_auxsp, auxsp);
}
