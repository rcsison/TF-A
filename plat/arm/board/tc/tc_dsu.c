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

/******************************************************************************
 * The following functions are defined as weak to allow a platform to override
 * the way the DSU driver is initialised and used.
 *****************************************************************************/
#pragma weak plat_tc_dsu_driver_init

/*TODO: Update TC specific DSU settings. Currently holds system defaults */
static const dsu_driver_data_t tc_dsu_data __unused = {
	.clusterpwrdwn_pwr = false,
	.clusterpwrdwn_mem_ret = false,
	.clusterpwrctlr_cache_pwr = 0U,
	.clusterpwrctlr_func_ret = 0U
};


void __init plat_tc_dsu_driver_init(void)
{
	dsu_driver_init(&tc_dsu_data);
}
