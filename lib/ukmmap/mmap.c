/* SPDX-License-Identifier: BSD-3-Clause */
/*
 *
 * Authors: Charalampos Mainas <charalampos.mainas@neclab.eu>
 *
 *
 * Copyright (c) 2019, NEC Europe Ltd., NEC Corporation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <uk/alloc.h>
#include <uk/print.h>
#include <string.h>
#include <uk/syscall.h>

struct mmap_addr {
	void *begin;
	void *end;
	void *backed;
	/* Dup of a mapped file, or -1 for an anonymous mapping. NumPy closes
	 * the fd it passed to mmap before flush, so the writeback keeps its own.
	 */
	int fd;
	off_t offset;
	int prot;
	int flags;
	/* Pages from uk_palloc. mmap's length is not always a page multiple,
	 * and uk_memalign rounded a 4MB map up to 8MB, which the buddy
	 * allocator no longer had free after Python started.
	 */
	unsigned long npages;
	struct mmap_addr *next;
};

static struct mmap_addr *mmap_addr;

static struct mmap_addr *mmap_find(void *addr, size_t len)
{
	struct mmap_addr *tmp;

	for (tmp = mmap_addr; tmp; tmp = tmp->next) {
		if (addr < tmp->begin || addr >= tmp->end)
			continue;
		if ((char *)addr + len > (char *)tmp->end)
			return NULL;
		return tmp;
	}
	return NULL;
}

/* MAP_SHARED writable mappings are a private buffer plus a writeback. msync
 * and the final munmap copy that buffer to the file at the mapped offset.
 */
static int mmap_writeback(struct mmap_addr *m, void *addr, size_t len)
{
	size_t done = 0;
	off_t off;

	if (m->fd < 0 || !(m->prot & PROT_WRITE) || !(m->flags & MAP_SHARED))
		return 0;
	if ((m->flags & MAP_PRIVATE))
		return 0;

	off = m->offset + (off_t)((char *)addr - (char *)m->begin);
	while (done < len) {
		ssize_t n = pwrite(m->fd, (char *)addr + done, len - done,
				   off + (off_t)done);

		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (n == 0)
			break;
		done += (size_t)n;
	}
	return 0;
}

static unsigned long mmap_page_count(size_t len)
{
	return (len + __PAGE_SIZE - 1) >> __PAGE_SHIFT;
}

/* Page allocator, not uk_memalign. The compat path stores a header and then
 * rounds up to the next power-of-two page count, so a 4MB map asked for 8MB.
 */
static void *mmap_pages(struct uk_alloc *a, size_t len, unsigned long *npages)
{
	unsigned long n;

	n = mmap_page_count(len);
	if (!n)
		return NULL;
	*npages = n;
	return uk_palloc(a, n);
}

static int mmap_track(void *mem, size_t len, size_t backed, int fd, off_t off,
		      int prot, int flags, unsigned long npages)
{
	struct mmap_addr *tmp = mmap_addr, *last = NULL, *new;

	new = uk_malloc(uk_alloc_get_default(), sizeof(*new));
	if (!new)
		return -ENOMEM;

	while (tmp) {
		last = tmp;
		tmp = tmp->next;
	}

	new->begin = mem;
	new->end = (char *)mem + len;
	new->backed = (char *)mem + backed;
	new->fd = fd;
	new->offset = off;
	new->prot = prot;
	new->flags = flags;
	new->npages = npages;
	new->next = NULL;
	if (!mmap_addr)
		mmap_addr = new;
	else
		last->next = new;
	return 0;
}

#if CONFIG_LIBVFSCORE
static void *mmap_file(void *addr, size_t len, int prot, int flags, int fildes,
		       off_t off)
{
	struct uk_alloc *a = uk_alloc_get_default();
	void *mem;
	int fd;
	size_t done = 0;
	unsigned long npages;

	if (addr || (flags & MAP_FIXED) || off < 0) {
		errno = EINVAL;
		return MAP_FAILED;
	}

	fd = dup(fildes);
	if (fd < 0)
		return MAP_FAILED;

	mem = mmap_pages(a, len, &npages);
	if (!mem) {
		close(fd);
		errno = ENOMEM;
		return MAP_FAILED;
	}
	memset(mem, 0, len);

	while (done < len) {
		ssize_t n = pread(fd, (char *)mem + done, len - done,
				  off + (off_t)done);

		if (n < 0) {
			int err = errno;

			if (err == EINTR)
				continue;
			uk_pfree(a, mem, npages);
			close(fd);
			errno = err;
			return MAP_FAILED;
		}
		if (n == 0)
			break;
		done += (size_t)n;
	}

	if (mmap_track(mem, len, len, fd, off, prot, flags, npages) < 0) {
		uk_pfree(a, mem, npages);
		close(fd);
		errno = ENOMEM;
		return MAP_FAILED;
	}
	return mem;
}
#endif /* CONFIG_LIBVFSCORE */

/**
 * This is not a correct implementation of mmap. It is just a trick that works
 * for Go but it needs to be revisited. Instead of mapping, it allocates len
 * bytes of memory and stores the beginninig and the end of that memory chunk
 * in struct mmap_addr. At first it checks if addr belongs to one of the memory
 * chunks that have been allocated in a previous call of mmap. If that is the
 * case addr is the return value. Otherwise a new memory block is allocated and
 * the return value is a pointer to the beginninig of that block.
 *
 * Go uses mmap always with:
 * @prot   =	either PROT_NONE or PROT_READ|PROT_WRITE,
 * @flags  =	as MAP_ANON|MAP_PRIVATE, or MAP_FIXED|MAP_ANON|MAP_PRIVATE
 *		or MAP_NORESERVE|MAP_ANON|MAP_PRIVATE
 * @fildes =	-1
 * @off    =	0
 *
 */

UK_SYSCALL_DEFINE(void*, mmap, void*, addr, size_t, len, int, prot,
		int, flags, int, fildes, off_t, off)
{
	struct mmap_addr *tmp = mmap_addr;

	if (!len) {
		errno = EINVAL;
		return (void *) -1;
	}

#if CONFIG_LIBVFSCORE
	/* Anonymous mappings pass fd -1. A real fd is a file map: read the
	 * bytes now and let msync write shared dirty pages back.
	 */
	if (fildes != -1 && !(flags & MAP_ANONYMOUS))
		return mmap_file(addr, len, prot, flags, fildes, off);
#endif /* CONFIG_LIBVFSCORE */

	/* Check if parameters match the ones that go use.
	 * Otherwise the mapping is not implemented.
	 */
	if (fildes != -1 || off) {
		errno = ENODEV;
		return MAP_FAILED;
	}
	if (!(prot & (PROT_READ|PROT_WRITE)) && (prot != 0)) {
		errno = EINVAL;
		return MAP_FAILED;
	}
	if (!(flags & (MAP_ANON|MAP_PRIVATE)) &&
			!(flags & (MAP_FIXED|MAP_ANON|MAP_PRIVATE)) &&
			!(flags & (MAP_NORESERVE|MAP_ANON|MAP_PRIVATE))) {
		errno = EINVAL;
		return MAP_FAILED;
	}

	while (tmp) {
		if (addr && addr >= tmp->begin && addr < tmp->end) {
			if ((char *)addr + len > (char *)tmp->backed) {
				errno = ENOMEM;
				return MAP_FAILED;
			}
			if (prot & (PROT_READ | PROT_WRITE))
				memset(addr, 0, len);
			return addr;
		}
		tmp = tmp->next;
	}

	/*
	 * PROT_NONE reserves an address span. OCaml reserves every domain's
	 * minor heap at once, then commits one slice with MAP_FIXED. Back
	 * only the start of a large reservation so the first slices have
	 * real memory without zeroing hundreds of megabytes.
	 */
	size_t backed = len;

	if (prot == 0 && backed > (8UL << 20))
		backed = 8UL << 20;

	struct uk_alloc *a = uk_alloc_get_default();
	unsigned long npages;
	void *mem = mmap_pages(a, backed, &npages);
	if (!mem) {
		uk_pr_err("mmap alloc failed len=%zu backed=%zu\n", len,
			  backed);
		errno = ENOMEM;
		return MAP_FAILED;
	}

	/* Committed mappings are used immediately. Reservations are zeroed
	 * on the MAP_FIXED commit of each slice.
	 */
	if (prot != 0)
		memset(mem, 0, backed);

	if (mmap_track(mem, len, backed, -1, 0, prot, flags, npages) < 0) {
		uk_pfree(a, mem, npages);
		errno = ENOMEM;
		return MAP_FAILED;
	}
	return mem;
}

/*
 * munmap frees len bytes os memory starting from addr.
 * addr needs to be a pointer to a memory block that has been allocated from
 * mmap. If len has the same value with the size of the memory block that has
 * been allocated from mmap the struct mmap_addr counterpart is destroyed.
 * Otherwise, we do nothing and unfortunately have to leak the memory. This is
 * inherent to the way this library works as it implements mmap on top of
 * ukalloc which does not provide any means to partially free memory or do a
 * realloc with the guarantee of not moving the existing allocation.
 */

UK_SYSCALL_DEFINE(int, munmap, void*, addr, size_t, len)
{
	struct mmap_addr *tmp = mmap_addr, *prev = NULL;

	if (!len) {
		errno = EINVAL;
		return -1;
	}

	if (!addr)
		return 0;

	while (tmp) {
		if (addr >= tmp->begin && addr < tmp->end) {
			/* We cannot release only some part of the allocation.
			 * In that case, pretend we have done it and hope
			 * everything will be fine
			 */
			if (len != (__uptr)tmp->end - (__uptr)tmp->begin)
				return 0;

			/* Dropping a shared writable map writes it back first.
			 * Leave the map in place if that write fails.
			 */
			if (mmap_writeback(tmp, tmp->begin,
					   (size_t)((char *)tmp->end -
						    (char *)tmp->begin)) < 0)
				return -1;

			if (!prev)
				mmap_addr = tmp->next;
			else
				prev->next = tmp->next;

			if (tmp->fd >= 0)
				close(tmp->fd);
			uk_pfree(uk_alloc_get_default(), addr, tmp->npages);
			uk_free(uk_alloc_get_default(), tmp);
			return 0;
		}

		tmp = tmp->next;
	}

	/* No matching region found. But it is ok anyway */
	return 0;
}

UK_LLSYSCALL_R_DEFINE(int, mremap, void*, old_address, size_t, old_size,
		size_t, new_size, int, flags, unsigned long, arg)
{
	return 0;
}

#if UK_LIBC_SYSCALLS
void *mremap(void *old_address __unused, size_t old_size __unused,
	     size_t new_size __unused, int flags __unused, ...)
{
	return NULL;
}
#endif

UK_SYSCALL_R_DEFINE(int, msync, void*, addr, size_t, length, int, flags)
{
	struct mmap_addr *m;

	(void)flags;
	if (!length)
		return 0;

	m = mmap_find(addr, length);
	if (!m)
		return -ENOMEM;
	if (mmap_writeback(m, addr, length) < 0)
		return -errno;
	return 0;
}

UK_SYSCALL_R_DEFINE(int, madvise, void*, addr, size_t, length, int, advice)
{
	UK_WARN_STUBBED();
	return 0;
}

UK_SYSCALL_R_DEFINE(int, mprotect, void*, addr, size_t, len, int, prot)
{
	UK_WARN_STUBBED();
	return 0;
}
