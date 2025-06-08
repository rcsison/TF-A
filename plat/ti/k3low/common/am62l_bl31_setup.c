/*
 * Copyright (C) 2025 Texas Instruments Incorporated - http://www.ti.com/
 * K3 SOC specific bl31_setup
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <board_def.h>
#include <common/debug.h>
#include <ti_sci.h>
#include <ti_sci_protocol.h>
#include <ti_sci_transport.h>

#include <plat_private.h>

/* Table of regions to map using the MMU */
const mmap_region_t plat_k3_mmap[] = {
	{ /* sentinel */ }
};

int ti_soc_init(void)
{
	int ret;

	ret = ti_sci_proc_request(PLAT_PROC_START_ID);
	if (ret) {
		ERROR("Unable to request host (%d)\n", ret);
		return ret;
	}

	/* Enable ACP interface */
	ret = ti_sci_proc_set_boot_ctrl(PLAT_PROC_START_ID, 0,
									PROC_BOOT_CTRL_FLAG_ARMV8_AINACTS);
	if (ret) {
		ERROR("Unable to set boot control (%d)\n", ret);
		return ret;
	}

	return 0;
}
