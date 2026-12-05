/* SPDX-License-Identifier: BSD-3-Clause */
#include <errno.h>
#include <string.h>

#include <uk/alloc.h>
#include <uk/arch/types.h>
#include <uk/boot.h>
#include <uk/console.h>
#include <uk/console/driver.h>
#include <uk/crash.h>
#include <uk/essentials.h>
#include <uk/lcpu.h>
#include <uk/plat/common/_time.h>
#include <uk/plat/common/bootinfo.h>
#include <uk/plat/memory.h>
#include <uk/plat/time.h>
#include <uk/pm.h>

#define PVM_NR_MMAP 222
#define PVM_PROT_RW 3
#define PVM_MAP_ANON_PRIVATE 0x22
#define PVM_WRITE_MAX 4096
#define PVM_SBI_TEZOS 0x0A000000
#define PVM_SBI_INBOX_NEXT 1
#define PVM_SBI_WRITE_OUTPUT 3
/* Platform services. Linux ecalls belong to Unikraft once the handler
 * below is registered, so the console, halt, and randomness stay on
 * this hypervisor interface.
 */
#define PVM_SBI_UK_CONSOLE 0x20
#define PVM_SBI_UK_HALT 0x21
#define PVM_SBI_UK_GETRANDOM 0x22
#define PVM_SBI_UK_SET_ECALL 0x24

extern void pvm_linux_ecall(void);

extern long pvm_syscall(long nr, long a, long b, long c, long d, long e,
			long f);
extern long pvm_sbi(long a0, long a1, long a2, long a3, long a4, long a5,
		    long a6, long a7);

static unsigned long pvm_ticks;

static void pvm_tick(void)
{
	pvm_ticks += 1000;
}

static long pvm_host(long nr, long a, long b, long c, long d, long e, long f)
{
	pvm_tick();
	return pvm_syscall(nr, a, b, c, d, e, f);
}

static long pvm_hyper(long fid, long a0, long a1, long a2, long a3, long a4,
		      long a5)
{
	pvm_tick();
	return pvm_sbi(a0, a1, a2, a3, a4, a5, fid, PVM_SBI_TEZOS);
}

long getrandom(void *buf, unsigned long buflen, unsigned int flags)
{
	(void)flags;
	long rc = pvm_hyper(PVM_SBI_UK_GETRANDOM, (long)buf, (long)buflen,
			    0, 0, 0, 0);

	if (rc < 0) {
		errno = (int)-rc;
		return -1;
	}
	return rc;
}

static __ssz pvm_write_fd(int fd, const char *buf, __sz len)
{
	__sz done = 0;

	while (done < len) {
		__sz chunk = len - done;
		long rc;

		if (chunk > PVM_WRITE_MAX)
			chunk = PVM_WRITE_MAX;
		rc = pvm_hyper(PVM_SBI_UK_CONSOLE, fd, (long)(buf + done),
			       (long)chunk, 0, 0, 0);
		if (rc < 0)
			return done ? (__ssz)done : (__ssz)rc;
		if (rc == 0)
			break;
		done += (__sz)rc;
	}
	return (__ssz)done;
}

static __ssz pvm_cout(struct uk_console *dev, const char *buf, __sz len)
{
	(void)dev;
	return pvm_write_fd(1, buf, len);
}

static __ssz pvm_cerr(struct uk_console *dev, const char *buf, __sz len)
{
	(void)dev;
	return pvm_write_fd(2, buf, len);
}

static const struct uk_console_ops pvm_console_ops = {
	.out = pvm_cout,
	.emerg_out = pvm_cerr,
};

static struct uk_console pvm_console;

static void pvm_console_init(void)
{
	uk_console_init(&pvm_console, "pvm", &pvm_console_ops,
			UK_CONSOLE_FLAG_STDOUT | UK_CONSOLE_FLAG_EMERG_STDOUT,
			UK_CONSOLE_CLASS_HVC);
	uk_console_register(&pvm_console);
}

void __noreturn pvm_exit(int code)
{
	pvm_hyper(PVM_SBI_UK_HALT, code, 0, 0, 0, 0, 0);
	for (;;)
		;
}

long pvm_inbox_next(void *buf, long len, __u32 *level, __u32 *index)
{
	pvm_tick();
	return pvm_sbi((long)buf, len, (long)level, (long)index, 0, 0,
		       PVM_SBI_INBOX_NEXT, PVM_SBI_TEZOS);
}

long pvm_write_output(const void *buf, long len)
{
	pvm_tick();
	return pvm_sbi((long)buf, len, 0, 0, 0, 0, PVM_SBI_WRITE_OUTPUT,
		       PVM_SBI_TEZOS);
}

static int pvm_syshalt(void)
{
	pvm_exit(0);
	return -1;
}

static int pvm_syscrash(void)
{
	pvm_exit(1);
	return -1;
}

static const struct uk_pm_ops pvm_pm_ops = {
	.syshalt = pvm_syshalt,
	.sysrestart = pvm_syscrash,
	.syscrash = pvm_syscrash,
};

/* One mapping may be only the largest buddy hole. Keep several so the
 * allocator has enough for a 1 MiB Unicode field and its copies.
 */
#define PVM_HEAP_REGIONS 16
#define PVM_HEAP_TARGET (256UL << 20)

static __u8 pvm_bootinfo_mem[UKPLAT_BOOTINFO_SIZE(PVM_HEAP_REGIONS)] __align(8);

int ukplat_memregion_count(void)
{
	struct ukplat_bootinfo *bi = ukplat_bootinfo_get();

	if (!bi)
		return 0;
	return (int)bi->mrds.count;
}

int ukplat_memregion_get(int i, struct ukplat_memregion_desc **mrd)
{
	struct ukplat_bootinfo *bi = ukplat_bootinfo_get();

	if (!bi || i < 0 || (unsigned)i >= bi->mrds.count)
		return -1;
	*mrd = &bi->mrds.mrds[i];
	return 0;
}

static struct uk_alloc *pvm_allocator;

int ukplat_memallocator_set(struct uk_alloc *a)
{
	if (!a || pvm_allocator)
		return -1;
	pvm_allocator = a;
	return 0;
}

struct uk_alloc *ukplat_memallocator_get(void)
{
	return pvm_allocator;
}

int ukplat_mem_init(void)
{
	return 0;
}

void ukplat_memregion_list_coalesce(struct ukplat_memregion_list *list)
{
	(void)list;
}

void time_block_until(__snsec until)
{
	(void)until;
}

void uk_crash_populate_descr(struct uk_lcpu_except_err_ctx *ctx,
			     struct uk_crash_descr *descr)
{
	(void)ctx;
	(void)descr;
}

static int pvm_publish_heaps(void **bases, const unsigned long *lens, unsigned n)
{
	struct ukplat_bootinfo *bi = (struct ukplat_bootinfo *)pvm_bootinfo_mem;
	unsigned i;

	memset(bi, 0, sizeof(pvm_bootinfo_mem));
	bi->magic = UKPLAT_BOOTINFO_MAGIC;
	bi->version = UKPLAT_BOOTINFO_VERSION;
	ukplat_memregion_list_init(&bi->mrds, PVM_HEAP_REGIONS);

	for (i = 0; i < n; i++) {
		struct ukplat_memregion_desc mrd = { 0 };
		int rc;

		mrd.pbase = (__paddr_t)bases[i];
		mrd.vbase = (__vaddr_t)bases[i];
		mrd.pg_off = 0;
		mrd.len = lens[i];
		mrd.pg_count = lens[i] / UK_PAGING_PAGE_SIZE;
		mrd.type = UKPLAT_MEMRT_FREE;
		mrd.flags = UKPLAT_MEMRF_READ | UKPLAT_MEMRF_WRITE;
		rc = ukplat_memregion_list_insert(&bi->mrds, &mrd);
		if (rc < 0)
			return rc;
	}
	ukplat_bootinfo_set(bi);
	return 0;
}

static long pvm_map_anon(unsigned long len)
{
	return pvm_host(PVM_NR_MMAP, 0, (long)len, PVM_PROT_RW,
			PVM_MAP_ANON_PRIVATE, -1, 0);
}

static int pvm_map_heap(void)
{
	static const unsigned long tries[] = {
		512UL << 20, 256UL << 20, 128UL << 20, 64UL << 20, 32UL << 20,
		8UL << 20, 1UL << 20,
	};
	void *bases[PVM_HEAP_REGIONS];
	unsigned long lens[PVM_HEAP_REGIONS];
	unsigned long total = 0;
	unsigned long chunk = 0;
	unsigned n = 0;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(tries); i++) {
		long rc = pvm_map_anon(tries[i]);

		if (rc < 0)
			continue;
		bases[n] = (void *)rc;
		lens[n] = tries[i];
		chunk = tries[i];
		total = tries[i];
		n = 1;
		break;
	}
	if (!n)
		return -1;

	/* A 512 MiB request often does not fit under the stack. Repeat the
	 * size that did fit until the allocator has 256 MiB.
	 */
	while (n < PVM_HEAP_REGIONS && total < PVM_HEAP_TARGET) {
		long rc = pvm_map_anon(chunk);

		if (rc < 0)
			break;
		bases[n] = (void *)rc;
		lens[n] = chunk;
		total += chunk;
		n++;
	}
	return pvm_publish_heaps(bases, lens, n);
}

void ukplat_time_init(void)
{
}

void ukplat_time_fini(void)
{
}

__u32 ukplat_time_get_irq(void)
{
	return 0;
}

__nsec ukplat_time_get_ticks(void)
{
	pvm_tick();
	return pvm_ticks;
}

__nsec ukplat_monotonic_clock(void)
{
	return ukplat_time_get_ticks();
}

__nsec ukplat_wall_clock(void)
{
	return ukplat_time_get_ticks();
}

void pvm_entry(void)
{
	struct ukplat_bootinfo *bi;

	pvm_console_init();
	uk_pm_ops_register(&pvm_pm_ops);
	if (pvm_map_heap())
		pvm_exit(1);
	/* Heap mapping still uses the Linux mmap ecall. Register after it
	 * so later Linux ecalls, including those from an exec'd program,
	 * enter Unikraft instead of the host.
	 */
	pvm_hyper(PVM_SBI_UK_SET_ECALL, (long)pvm_linux_ecall, 0, 0, 0, 0, 0);
	uk_lcpu_init(uk_lcpu_get_current());
	bi = ukplat_bootinfo_get();
	uk_boot_early_init(bi);
	uk_boot_entry();
}
