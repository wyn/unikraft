/* SPDX-License-Identifier: BSD-3-Clause */
#ifndef __UKARCH_SPINLOCK_H__
#error Do not include this header directly
#endif

#include <uk/essentials.h>
#include <uk/atomic.h>

struct __align(8) __spinlock {
	volatile int lock;
};

#define UKARCH_SPINLOCK_INITIALIZER() { 0 }

static inline void ukarch_spin_init(struct __spinlock *lock)
{
	lock->lock = 0;
}

static inline void ukarch_spin_lock(struct __spinlock *lock)
{
	int got;

	__asm__ __volatile__(
		"1: amoswap.w.aq %0, %2, (%1)\n"
		"bnez %0, 1b\n"
		: "=&r"(got)
		: "r"(&lock->lock), "r"(1)
		: "memory");
}

static inline void ukarch_spin_unlock(struct __spinlock *lock)
{
	__asm__ __volatile__(
		"amoswap.w.rl zero, zero, (%0)\n"
		:
		: "r"(&lock->lock)
		: "memory");
}

static inline int ukarch_spin_trylock(struct __spinlock *lock)
{
	int prev;

	__asm__ __volatile__(
		"amoswap.w.aq %0, %2, (%1)\n"
		: "=&r"(prev)
		: "r"(&lock->lock), "r"(1)
		: "memory");
	return prev == 0;
}

static inline int ukarch_spin_is_locked(struct __spinlock *lock)
{
	return UK_READ_ONCE(lock->lock);
}
