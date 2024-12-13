/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:	BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __PLAT_DRAM_H__
#define __PLAT_DRAM_H__

#include <plat_board_cfg.h>

uint64_t ody_dram_size(void);
uint64_t memory_region_get_info(int index, uint64_t *start);
uint64_t ody_dram_reserve(uint64_t size, ccs_region_index_t index, int *new_index);
int adjust_asc_region(ccs_region_index_t index, uint64_t size, int *new_index);
uint64_t ody_dram_cut_region_tail(uint64_t size, ccs_region_index_t index);
#endif
