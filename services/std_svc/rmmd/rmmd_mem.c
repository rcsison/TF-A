/*
 * Copyright (c) 2024-2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>

#include <common/debug.h>

#include <plat/common/platform.h>
#include <services/rmmd_svc.h>

#define MEMRESERVE_FLAG_LOCALCPU		(1U << 0)
#define MEMRESERVE_NR_FLAGS		1U

#define MEMRESERVE_ALIGNMENT_SHIFT	56U

int rmmd_reserve_memory(size_t size, uint64_t *arg)
{
	uint64_t flags = *arg & GENMASK(MEMRESERVE_ALIGNMENT_SHIFT - 1, 0);
	unsigned long alignment = 1ULL << (*arg >> MEMRESERVE_ALIGNMENT_SHIFT);
	uintptr_t addr;

	VERBOSE("%s(%ld, 0x%lx);\n", __func__, size, *arg);

	/* Any unknown flag forces an error return. */
	if ((flags & ~((1UL << MEMRESERVE_NR_FLAGS) - 1)) != 0U) {
		return E_RMM_INVAL;
	}

	addr = plat_rmmd_reserve_memory(size, alignment);
	if (addr == 0UL) {
		return E_RMM_NOMEM;
	}

	*arg = addr;

	return E_RMM_OK;
}
