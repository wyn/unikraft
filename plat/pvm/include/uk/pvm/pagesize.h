/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UK_PVM_PAGESIZE_H__
#define __UK_PVM_PAGESIZE_H__

#ifndef UK_PAGING_PAGE_SIZE
#define UK_PAGING_PAGE_SIZE 0x1000UL
#endif

#ifndef UK_PAGING_PAGE_ALIGNED
#define UK_PAGING_PAGE_ALIGNED(addr) \
	(!((__sz)(addr) & (UK_PAGING_PAGE_SIZE - 1)))
#endif

#ifndef UK_PAGING_PAGE_ALIGN_UP
#define UK_PAGING_PAGE_ALIGN_UP(addr) \
	(((addr) + UK_PAGING_PAGE_SIZE - 1) & ~(UK_PAGING_PAGE_SIZE - 1))
#endif

#ifndef UK_PAGING_PAGE_ALIGN_DOWN
#define UK_PAGING_PAGE_ALIGN_DOWN(addr) \
	((addr) & ~(UK_PAGING_PAGE_SIZE - 1))
#endif

#ifndef UK_PAGING_PAGE_COUNT
#define UK_PAGING_PAGE_COUNT(len) \
	(((len) + UK_PAGING_PAGE_SIZE - 1) / UK_PAGING_PAGE_SIZE)
#endif

#endif
