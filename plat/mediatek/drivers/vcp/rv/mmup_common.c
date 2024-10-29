/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <inttypes.h>
#include <common/debug.h>
#include <lib/mmio.h>
#include <lib/xlat_tables/xlat_tables_v2.h>
#include <drivers/mtk_iommu_public.h>

#include "vcp_helper.h"
#include "vcp_reg.h"
#include "mmup_common.h"

#define MODULE_TAG "[MMUP]"

#define ALIGN(value, align) (((value) + ((align) - 1)) & (~((align) - 1)))

int mmup_smc_rstn_set(uint64_t boot_ok)
{
	VERBOSE("%s: %s === %" PRId64 "\n", MODULE_TAG, __func__, boot_ok);

	/* trigger halt isr, or vcp enter wfi */
	if (mmio_read_32(VCP_GPR_CORE1_REBOOT) != 0 &&
		mmio_read_32(VCP_R_CORE1_STATUS) != 0 &&
		/* not power on */
		(mmio_read_32(VCP_R_GIPC_IN_SET) & B_GIPC3_SETCLR_1) == 0 &&
		(mmio_read_32(VCP_R_GIPC_IN_CLR) & B_GIPC3_SETCLR_1) == 0 &&
		/* not halt isr */
		mmio_read_32(VCP_GPR_CORE1_REBOOT) != VCP_CORE_RDY_TO_REBOOT
		/* not WDT ready to reboot */
		) {
		ERROR("%s: [%s] mmup reset set fail!GIPC 0x%x 0x%x REBOOT 0x%x\n",
			MODULE_TAG, __func__, mmio_read_32(VCP_R_GIPC_IN_SET),
				mmio_read_32(VCP_R_GIPC_IN_CLR),
				mmio_read_32(VCP_GPR_CORE1_REBOOT));
				return -1;
	}

	mmio_write_32(VCP_R_CORE1_SW_RSTN_SET, 1);

	/* Reset sec control */
	mmio_write_32(VCP_R_SEC_CTRL_2, 0);

	/* Reset domain setting */
	mmio_write_32(VCP_R_S_DOM_EN0_31, 0x0);
	mmio_write_32(VCP_R_S_DOM_EN32_63, 0x0);
	mmio_write_32(VCP_R_NS_DOM_EN0_31, 0x0);
	mmio_write_32(VCP_R_NS_DOM_EN32_63, 0x0);

	/* Reset sec setting */
	mmio_clrbits_32(VCP_R_DYN_SECURE,
		RESET_NS_SECURE_B_REGION << VCP_NS_SECURE_B_REGION_ENABLE);

	if (boot_ok)
		mmio_write_32(VCP_GPR_CORE1_REBOOT, VCP_CORE_REBOOT_OK);

	dsbsy();
	return 0;
}

int mmup_smc_rstn_clr(uint64_t do_restore)
{
	VERBOSE("%s: %s ===\n", MODULE_TAG, __func__);

	if ((mmio_read_32(VCP_R_CORE1_SW_RSTN_SET) & 0x1) == 1) {
		ERROR("%s: [%s] mmup not reset set !\n", MODULE_TAG, __func__);
		return -1;
	}

	mmio_write_32(VCP_R_SEC_DOMAIN_MMPC, VCP_DOMAIN_SET_MMPC);

	/* Enable IOVA Mode */
	mmio_write_32(VCP_R_AXIOMMUEN_DEV_APC, 0x1);

	/* Reset secure setting */
	mmio_setbits_32(VCP_R_SEC_CTRL_2, (1 << CORE1_SEC_BIT_SEL));

	/* l2tcm offset*/
	mmio_setbits_32(VCP_R_SEC_CTRL, VCP_OFFSET_ENABLE_P|VCP_OFFSET_ENABLE_B);
	mmio_write_32(R_L2TCM_OFFSET_RANGE_0_LOW, 0x0);
	mmio_write_32(R_L2TCM_OFFSET_RANGE_0_HIGH, ALIGN(g_mmup_fw_size, VCP_ALIGN_4096));
	mmio_write_32(R_L2TCM_OFFSET, g_l2tcm_offset);

#if CONFIG_MTK_DEVAPC_MMUP
	if ((mmio_read_32(VCP_APC_CON) & VCP_APC_SEN) == 0)
		ERROR("%s: [%s] mmup dapc not enabled !\n", MODULE_TAG, __func__);
#endif

	/* start vcp */
	mmio_write_32(VCP_R_CORE1_SW_RSTN_CLR, 1);
	dsbsy();
	return 0;
}

