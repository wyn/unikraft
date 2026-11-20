/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_PLAT_PAL_START_H__
#define __UK_PLAT_PAL_START_H__

#define UK_PAL_SENTRY_SYM pvm_sentry
#define UK_PAL_SSTACKP_SYM pvm_sstackp
#define UK_PAL_SARG_SYM pvm_sarg

#if !__ASSEMBLY__
extern __uptr pvm_sentry;
extern __uptr pvm_sstackp;
extern __uptr pvm_sarg;
#endif

#endif
