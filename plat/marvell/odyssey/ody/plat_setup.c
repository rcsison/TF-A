/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch.h>
#include <platform_def.h>
#include <lib/xlat_tables/xlat_tables_v2.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <ody_def.h>
#include <plat_ody.h>

#define NS_MAP_DRAM	MAP_REGION_FLAT(	\
			NS_DRAM_DEFAULT_BASE,	\
			NS_DRAM_DEFAULT_SIZE,	\
			MT_MEMORY | MT_RW | MT_NS)

mmap_region_t plat_mmap[] = {
	NS_MAP_DRAM,
};

mmap_region_t *plat_ody_get_mmap(void)
{
	return plat_mmap;
}
