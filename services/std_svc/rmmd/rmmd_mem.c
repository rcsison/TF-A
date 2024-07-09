/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <stdint.h>

#include <common/debug.h>

#include <lib/xlat_tables/xlat_tables_v2.h>
#include <services/rmmd_svc.h>

#define MEMRESERVE_FLAG_LOCALCPU		(1U << 0)
#define MEMRESERVE_NR_FLAGS		1U

#define MEMRESERVE_ALIGNMENT_SHIFT	56U

static uintptr_t top_mem = RMM_LIMIT;

static uintptr_t reserve_memory(size_t size, unsigned long alignment)
{
	uint64_t align_mask = alignment - 1;
	uintptr_t addr;

	addr = (top_mem - size) & ~align_mask;
	if (addr < RMM_PAYLOAD_LIMIT) {
		return 0;
	}
	top_mem = addr;

	return addr;
}

int rmmd_reserve_memory(size_t size, uint64_t *arg)
{
	uint64_t flags = *arg & GENMASK(MEMRESERVE_ALIGNMENT_SHIFT - 1, 0);
	uint64_t alignment = 1ULL << (*arg >> MEMRESERVE_ALIGNMENT_SHIFT);
	uintptr_t addr;

	VERBOSE("%s(%ld, 0x%lx);\n", __func__, size, *arg);

	/* Any unknown flag forces an error return. */
	if ((flags & ~((1UL << MEMRESERVE_NR_FLAGS) - 1)) != 0U) {
		return E_RMM_INVAL;
	}

	addr = reserve_memory(size, alignment);
	if (addr == 0UL) {
		return E_RMM_NOMEM;
	}

	*arg = addr;

	return E_RMM_OK;
}
