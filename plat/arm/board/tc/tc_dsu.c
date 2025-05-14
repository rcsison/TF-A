/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <platform_def.h>

#include <common/debug.h>
#include <drivers/arm/dsu.h>
#include <lib/utils.h>

/*TODO: Update TC specific DSU settings. Currently holds system defaults */
static const dsu_driver_data_t tc_dsu_data __unused = {
	.clusterpwrdwn_pwr = false,
	.clusterpwrdwn_mem_ret = false,
	.clusterpwrctlr_cache_pwr = 0U,
	.clusterpwrctlr_func_ret = 0U
};

void __init plat_dsu_driver_init(void)
{
	dsu_driver_init(&tc_dsu_data);
}
