/*
 * Copyright (c) 2013-2014, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MMIO_H
#define MMIO_H

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <drivers/delay_timer.h>

static inline void mmio_write_8(uintptr_t addr, uint8_t value)
{
	*(volatile uint8_t*)addr = value;
}

static inline uint8_t mmio_read_8(uintptr_t addr)
{
	return *(volatile uint8_t*)addr;
}

static inline void mmio_write_16(uintptr_t addr, uint16_t value)
{
	*(volatile uint16_t*)addr = value;
}

static inline uint16_t mmio_read_16(uintptr_t addr)
{
	return *(volatile uint16_t*)addr;
}

static inline void mmio_clrsetbits_16(uintptr_t addr,
				uint16_t clear,
				uint16_t set)
{
	mmio_write_16(addr, (mmio_read_16(addr) & ~clear) | set);
}

static inline void mmio_write_32(uintptr_t addr, uint32_t value)
{
	*(volatile uint32_t*)addr = value;
}

static inline uint32_t mmio_read_32(uintptr_t addr)
{
	return *(volatile uint32_t*)addr;
}

static inline void mmio_write_64(uintptr_t addr, uint64_t value)
{
	*(volatile uint64_t*)addr = value;
}

static inline uint64_t mmio_read_64(uintptr_t addr)
{
	return *(volatile uint64_t*)addr;
}

static inline void mmio_clrbits_32(uintptr_t addr, uint32_t clear)
{
	mmio_write_32(addr, mmio_read_32(addr) & ~clear);
}

static inline void mmio_setbits_32(uintptr_t addr, uint32_t set)
{
	mmio_write_32(addr, mmio_read_32(addr) | set);
}

static inline void mmio_clrsetbits_32(uintptr_t addr,
				uint32_t clear,
				uint32_t set)
{
	mmio_write_32(addr, (mmio_read_32(addr) & ~clear) | set);
}

/**
 * mmio_read_poll_timeout - Continuously check an address until a specific
 * condition is satisfied or a timeout is reached.
 * @op: The mmio_read_* operator to read the register
 * @val: The variable where the read value is stored.
 * @cond: The condition used to stop polling, which can be a macro using @val.
 * @timeout_us: Timeout in microseconds.
 * @args: Arguments to be passed to @op.
 *
 * Return: 0 if the condition @cond is evaluated to true within @timeout_us
 *         microseconds, or -ETIMEOUT in case of a timeout. In either case,
 *         the last read value will be stored in @val.
 */
#define mmio_read_poll_timeout(op, val, cond, timeout_us, args...)\
({\
	int _rv = -ETIMEDOUT; \
	uint32_t _tout_us = (timeout_us); \
	uint64_t _tout = timeout_init_us(_tout_us);\
	do {\
		(val) = (op)(args);\
		if (cond) { \
			_rv = 0;\
			break;\
		} \
	} while (!timeout_elapsed(_tout));\
	_rv;\
})

#define mmio_read_32_poll_timeout(addr, val, cond, timeout_us) \
	mmio_read_poll_timeout(&mmio_read_32, val, cond, timeout_us, addr)

#endif /* MMIO_H */
