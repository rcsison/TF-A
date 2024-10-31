/*
 * Copyright (c) 2024, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <common/debug.h>
#include <lib/mmio.h>
#include <lib/mtk_init/mtk_init.h>
#include <mtk_dcm_utils.h>

#define DCM_OFF	false
#define DCM_ON	true

enum dcm_type {
	DCM_TYPE_INFRA,
	DCM_TYPE_MCUSYS,
	DCM_TYPE_MCUSYS_ACP,
	DCM_TYPE_MCUSYS_ADB,
	DCM_TYPE_MCUSYS_APB,
	DCM_TYPE_MCUSYS_BUS,
	DCM_TYPE_MCUSYS_CBIP,
	DCM_TYPE_MCUSYS_CHI_MON,
	DCM_TYPE_MCUSYS_CORE,
	DCM_TYPE_MCUSYS_DSU_ACP,
	DCM_TYPE_MCUSYS_EBG,
	DCM_TYPE_MCUSYS_GIC_SPI,
	DCM_TYPE_MCUSYS_IO,
	DCM_TYPE_MCUSYS_L3C,
	DCM_TYPE_MCUSYS_STALL,
	DCM_TYPE_PERI,
	DCM_TYPE_VLP,
};

static int dcm_infra(bool on)
{
	dcm_bcrm_apinfra_io_ctrl_ao_infra_bus_dcm(on);
	dcm_bcrm_apinfra_io_noc_ao_infra_bus_dcm(on);
	dcm_bcrm_apinfra_mem_ctrl_ao_infra_bus_dcm(on);
	dcm_bcrm_apinfra_mem_intf_noc_ao_infra_bus_dcm(on);

	return 0;
}

static int dcm_mcusys(bool on)
{
	dcm_mcusys_par_wrap_mcu_misc_dcm(on);

	return 0;
}

static int dcm_mcusys_acp(bool on)
{
	dcm_mcusys_par_wrap_mcu_acp_dcm(on);

	return 0;
}

static int dcm_mcusys_adb(bool on)
{
	dcm_mcusys_par_wrap_mcu_adb_dcm(on);

	return 0;
}

static int dcm_mcusys_apb(bool on)
{
	dcm_mcusys_par_wrap_mcu_apb_dcm(on);

	return 0;
}

static int dcm_mcusys_bus(bool on)
{
	dcm_mcusys_par_wrap_mcu_bus_qdcm(on);

	return 0;
}

static int dcm_mcusys_cbip(bool on)
{
	dcm_mcusys_par_wrap_mcu_cbip_dcm(on);

	return 0;
}

static int dcm_mcusys_chi_mon(bool on)
{
	dcm_mcusys_par_wrap_mcu_chi_mon_dcm(on);

	return 0;
}

static int dcm_mcusys_core(bool on)
{
	dcm_mcusys_par_wrap_mcu_core_qdcm(on);

	return 0;
}

static int dcm_mcusys_dsu_acp(bool on)
{
	dcm_mcusys_par_wrap_mcu_dsu_acp_dcm(on);

	return 0;
}

static int dcm_mcusys_ebg(bool on)
{
	dcm_mcusys_par_wrap_mcu_ebg_dcm(on);

	return 0;
}

static int dcm_mcusys_gic_spi(bool on)
{
	dcm_mcusys_par_wrap_mcu_gic_spi_dcm(on);

	return 0;
}

static int dcm_mcusys_io(bool on)
{
	dcm_mcusys_par_wrap_mcu_io_dcm(on);

	return 0;
}

static int dcm_mcusys_l3c(bool on)
{
	dcm_mcusys_par_wrap_mcu_l3c_dcm(on);

	return 0;
}

static int dcm_mcusys_stall(bool on)
{
	dcm_mcusys_par_wrap_mcu_stalldcm(on);

	return 0;
}

static int dcm_peri(bool on)
{
	return 0;
}

static int dcm_vlp(bool on)
{
	dcm_vlp_ao_bcrm_vlp_bus_dcm(on);

	return 0;
}

struct dcm {
	enum dcm_type type;
	bool state;
	int (*set_state)(bool on);
};

static struct dcm dcms[] = {
	{ DCM_TYPE_INFRA, DCM_ON, dcm_infra },
	{ DCM_TYPE_MCUSYS, DCM_ON, dcm_mcusys },
	{ DCM_TYPE_MCUSYS_ACP, DCM_ON, dcm_mcusys_acp },
	{ DCM_TYPE_MCUSYS_ADB, DCM_ON, dcm_mcusys_adb },
	{ DCM_TYPE_MCUSYS_APB, DCM_ON, dcm_mcusys_apb },
	{ DCM_TYPE_MCUSYS_BUS, DCM_ON, dcm_mcusys_bus },
	{ DCM_TYPE_MCUSYS_CBIP, DCM_ON, dcm_mcusys_cbip },
	{ DCM_TYPE_MCUSYS_CHI_MON, DCM_ON, dcm_mcusys_chi_mon },
	{ DCM_TYPE_MCUSYS_CORE, DCM_ON, dcm_mcusys_core },
	{ DCM_TYPE_MCUSYS_DSU_ACP, DCM_ON, dcm_mcusys_dsu_acp },
	{ DCM_TYPE_MCUSYS_EBG, DCM_ON, dcm_mcusys_ebg },
	{ DCM_TYPE_MCUSYS_GIC_SPI, DCM_ON, dcm_mcusys_gic_spi },
	{ DCM_TYPE_MCUSYS_IO, DCM_ON, dcm_mcusys_io },
	{ DCM_TYPE_MCUSYS_L3C, DCM_ON, dcm_mcusys_l3c },
	{ DCM_TYPE_MCUSYS_STALL, DCM_ON, dcm_mcusys_stall },
	{ DCM_TYPE_PERI, DCM_ON, dcm_peri },
	{ DCM_TYPE_VLP, DCM_ON, dcm_vlp },
};

int mtk_dcm_init(void)
{
	for (int i = 0; i < ARRAY_SIZE(dcms); i++)
		dcms[i].set_state(dcms[i].state);

	return 0;
}

MTK_PLAT_SETUP_0_INIT(mtk_dcm_init);
