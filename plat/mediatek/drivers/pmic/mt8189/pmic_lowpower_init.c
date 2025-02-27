/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>

#include <common/debug.h>

#include <drivers/pmic/mt6359p_set_lowpower.h>
#include <drivers/pmic/pmic_swap_api.h>
#include <drivers/pmic_wrap_api.h>
#include <lib/mtk_init/mtk_init.h>

#define LP_INIT_SETTING_VERIFIED	0


static int pmic_lowpower_init(void)
{
#if LP_INIT_SETTING_VERIFIED

#endif

	return 0;
}

MTK_PLAT_SETUP_0_INIT(pmic_lowpower_init);
