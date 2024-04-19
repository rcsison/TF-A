/*
 * Copyright (c) 2013-2016, Arm Limited and Contributors. All rights reserved.
 * Copyright (c) 2016-2022, Xilinx Inc.
 * Copyright (c) 2022-2024, Advanced Micro Devices, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdint.h>

#include <plat/common/platform.h>

static const uint8_t plat_power_domain_tree_desc[] = {1, 4};

const uint8_t *plat_get_power_domain_tree_desc(void)
{
	return plat_power_domain_tree_desc;
}
