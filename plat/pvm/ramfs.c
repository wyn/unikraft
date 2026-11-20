/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Newc cpio image linked into the guest. open() inside the unikernel
 * reads this; it never becomes a host openat.
 */
#include <string.h>

#include <uk/arch/types.h>
#include <uk/config.h>

#if !CONFIG_LIBVFSCORE
#define __NEED_size_t
#define __NEED_ssize_t
#include <errno.h>
#include <nolibc-internal/shareddefs.h>
#include <stdarg.h>
#endif

extern const char _pvm_ramfs_start[];
extern const char _pvm_ramfs_end[];

static unsigned long pvm_hex8(const char *s)
{
	unsigned long v = 0;
	int i;

	for (i = 0; i < 8; i++) {
		char c = s[i];
		unsigned long d;

		if (c >= '0' && c <= '9')
			d = c - '0';
		else if (c >= 'a' && c <= 'f')
			d = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F')
			d = c - 'A' + 10;
		else
			return 0;
		v = (v << 4) | d;
	}
	return v;
}

static const char *pvm_align4(const char *p, const char *base)
{
	unsigned long off = (unsigned long)(p - base);

	off = (off + 3UL) & ~3UL;
	return base + off;
}

int pvm_ramfs_lookup(const char *path, const void **data, unsigned long *len)
{
	const char *archive = _pvm_ramfs_start;
	const char *end = _pvm_ramfs_end;
	const char *p = archive;
	const char *want = path;

	if (!path)
		return -1;
	while (*want == '/')
		want++;

	while (p + 110 <= end) {
		unsigned long namesz, filesz;
		const char *name, *file, *next;

		if (memcmp(p, "070701", 6) != 0 && memcmp(p, "070702", 6) != 0)
			return -1;

		filesz = pvm_hex8(p + 54);
		namesz = pvm_hex8(p + 94);
		name = p + 110;
		if (name + namesz > end)
			return -1;
		if (strcmp(name, "TRAILER!!!") == 0)
			return -1;

		file = pvm_align4(name + namesz, archive);
		next = pvm_align4(file + filesz, archive);
		if (next > end)
			return -1;

		while (*name == '/')
			name++;
		if (strcmp(name, want) == 0) {
			if (data)
				*data = file;
			if (len)
				*len = filesz;
			return 0;
		}
		p = next;
	}
	return -1;
}

#if !CONFIG_LIBVFSCORE
#define PVM_FD_BASE 3
#define PVM_FD_MAX 16

struct pvm_fd {
	const char *data;
	unsigned long len;
	unsigned long off;
	int used;
};

static struct pvm_fd pvm_fds[PVM_FD_MAX];

int open(const char *path, int flags, ...)
{
	const void *data;
	unsigned long len;
	int i;

	(void)flags;
	if (pvm_ramfs_lookup(path, &data, &len) != 0) {
		errno = ENOENT;
		return -1;
	}
	for (i = PVM_FD_BASE; i < PVM_FD_MAX; i++) {
		if (pvm_fds[i].used)
			continue;
		pvm_fds[i].data = data;
		pvm_fds[i].len = len;
		pvm_fds[i].off = 0;
		pvm_fds[i].used = 1;
		return i;
	}
	errno = EMFILE;
	return -1;
}

ssize_t read(int fd, void *buf, size_t count)
{
	struct pvm_fd *f;
	unsigned long left;

	if (fd < PVM_FD_BASE || fd >= PVM_FD_MAX || !pvm_fds[fd].used) {
		errno = EBADF;
		return -1;
	}
	f = &pvm_fds[fd];
	left = f->len - f->off;
	if (count > left)
		count = left;
	memcpy(buf, f->data + f->off, count);
	f->off += count;
	return (ssize_t)count;
}

int close(int fd)
{
	if (fd < PVM_FD_BASE || fd >= PVM_FD_MAX || !pvm_fds[fd].used) {
		errno = EBADF;
		return -1;
	}
	pvm_fds[fd].used = 0;
	return 0;
}
#endif /* !CONFIG_LIBVFSCORE */
