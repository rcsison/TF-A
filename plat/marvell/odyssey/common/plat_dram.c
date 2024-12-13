/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <platform_def.h>
#include <string.h>
#include <debug.h>
#include <plat_board_cfg.h>
#include <plat_dram.h>

/* Limit 128M memory allocation */
#define RESERVED_MEM_SIZE_LIMIT		(128 * 1024 * 1024)

static inline uint32_t popcnt(uint64_t val)
{
	uint64_t x, x2 = val;

	x2 = x2 - ((x2 >> 1) & 0x5555555555555555ull);
	/* Every 2 bits holds the sum of every pair of bits (32) */
	x2 = ((x2 >> 2) & 0x3333333333333333ull) + (x2 & 0x3333333333333333ull);
	/* Every 4 bits holds the sum of every 4-set of bits (3 significant bits) (16) */
	x2 = (x2 + (x2 >> 4)) & 0x0F0F0F0F0F0F0F0Full;
	/* Every 8 bits holds the sum of every 8-set of bits (4 significant bits) (8) */

	x = x2 * 0x0101010101010101ull >> 56;

	/* The lower 8 bits hold the popcnt */
	return x;  /* (7 significant bits) */
}

uint64_t ody_dram_size(void)
{
	uint64_t addr = 0, size;

	size = memory_region_get_info(NSECURE_NONPRESERVE, &addr);

	size -= plat_ody_bcfg->reserved_os_memory_size;

	return size;
}

uint64_t ody_dram_reserve(uint64_t size, ccs_region_index_t index, int *new_index)
{
	uint64_t addr = 0;
	uint64_t mem_size;

	/* Support memory reservation from NSECURE_NONPRESERVE only */
	if (index != NSECURE_NONPRESERVE) {
		ERROR("%s: Unsupported memory reservation type %d\n",
		      __func__, index);
		return 0;
	}

	if ((size > RESERVED_MEM_SIZE_LIMIT)) {
		ERROR("%s: Memory reservation exceeds limit %x Requested size %lx\n",
		      __func__, RESERVED_MEM_SIZE_LIMIT, size);
		return 0;
	}

	/* size in multiple of 16M */
	if (size & 0xffffff) {
		size &= ~0xffffffull;
		size += 0x1000000;
	}

	if (adjust_asc_region(NSECURE_NONPRESERVE, size, new_index)) {
		ERROR("%s: Failed to adjust asc region %d for size %lx\n",
		      __func__, index, size);
		return 0;
	}
	mem_size = memory_region_get_info(NSECURE_NONPRESERVE, &addr);
	return (addr + mem_size);
}

/*
 * Reduce NSECURE_NONPRESERVE size but do not allocate a new region
 * for the cut chunk. Should be called after NSEC_LMT_REGION was
 * cut from NSECURE_NONPRESERVE
 */
uint64_t ody_dram_cut_region_tail(uint64_t size, ccs_region_index_t index)
{
	uint64_t addr = 0;
	uint64_t mem_size;

	if (index != NSECURE_NONPRESERVE) {
		ERROR("%s: Unsupported memory reservation type %d\n", __func__, index);
		return 0;
	}

	if ((size > RESERVED_MEM_SIZE_LIMIT) ||
		(plat_ody_bcfg->reserved_os_memory_size + size > RESERVED_MEM_SIZE_LIMIT)) {
		ERROR("%s: Memory reservation exceeds limit %x\n", __func__,
			RESERVED_MEM_SIZE_LIMIT);
		ERROR("%s: Reserved mem size = %x, Requested size %lx\n", __func__,
			plat_ody_bcfg->reserved_os_memory_size, size);
		return 0;
	}

	mem_size = memory_region_get_info(NSECURE_NONPRESERVE, &addr);
	if ((mem_size - plat_ody_bcfg->reserved_os_memory_size) > size) {
		plat_ody_bcfg->reserved_os_memory_size += size;
		mem_size -= plat_ody_bcfg->reserved_os_memory_size;
		return addr + mem_size;
	}
	return 0;
}
