/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>

#include <drivers/pmic/pmic_set_lowpower.h>
#include <drivers/spmi/spmi_common.h>

#include <common/debug.h>
#include <lib/mmio.h>

#include "../common/mt_spm_constraint.h"
#include <lib/mtk_init/mtk_init.h>
#include "mt_spm_pmic_lp.h"
#include "mt_spm_reg.h"

/* SPMI_M: 6363, SPMI_P: 6373/6316 */
static const uint8_t lp_pmic_slvid[] = {
	MT6363_SLAVE,
	MT6373_SLAVE,
	MT6316_S8_SLAVE,
	MT6316_S6_SLAVE,
	MT6316_S7_SLAVE,
	MT6316_S15_SLAVE,
};

/* SPMI_MASTER_1 for SPMI_M, SPMI_MASTER_P_1 for SPMI_P */
static const uint8_t lp_pmic_spmi_master[] = {
	SPMI_MASTER_1,
	SPMI_MASTER_P_1,
	SPMI_MASTER_P_1,
	SPMI_MASTER_P_1,
	SPMI_MASTER_P_1,
	SPMI_MASTER_P_1,
};

#ifdef MTK_SPM_PMIC_GS_DUMP
static struct pmic_gs_info pmic_gs_dump_info;
static char *pmic_str[] = {
	[LP_MT6363] = "MT6363",
	[LP_MT6373] = "MT6373",
	[LP_MT6316_1] = "MT6316_1",
	[LP_MT6316_2] = "MT6316_2",
	[LP_MT6316_3] = "MT6316_3",
	[LP_MT6316_4] = "MT6316_4",
};
#endif
struct spmi_device *lp_sdev[LP_PMIC_SLAVE_NUM];

static unsigned int vcore_sram_suspend_vol = 88;
static bool vcore_sram_lp_enable = true;
static bool vcore_lp_enable = true;

#define VSRAM_CORE_0_55V		(88)
#define VSRAM_CORE_0_75V		(120)


/* VSRAM_CORE Low bound */
#ifdef MTK_AGING_FLAVOR_LOAD
#define SUSPEND_AGING_VAL_SHIFT		(3)	/* aging margin + 1 */
#define SUSPEND_AGING_VAL_DEFAULT	(85)	/* sign off - 5% */
#define VSRAM_CORE_LOWBOUND		(74 - SUSPEND_AGING_VAL_SHIFT)
#else
#define VSRAM_CORE_LOWBOUND		(74)
#endif

static unsigned int get_vcore_sram_suspend_vol(void)
{
	unsigned char value;
	/* Set vcore_sram to 0.55V by default */
	value = 88;
#ifdef MTK_SUSPEND_VOL_BIN_SUPPORT
static const unsigned int vlp_vb_efuse_val_arr[] = {
	88, 88, 88, 88, 88, 88, 88, 88,
	88, 88, 88, 88, 88, 88, 87, 86,
	85, 84, 83, 82, 81, 80, 79, 78,
	77, 76, 75, 88, 88, 88, 88, 88};

#define VOLBIN_EFUSE_VAL_ARR_SIZE	ARRAY_SIZE(vlp_vb_efuse_val_arr)
#define SOC_VB_REG			(EFUSEC_BASE + 0xD3C)
#define SUSPEND_VB_USE_SHIFT		(22)
#define SUSPEND_VB_USE_MASK		(0x1f)
	unsigned int volbin_efuse_reg;

	volbin_efuse_reg = mmio_read_32(SOC_VB_REG);
	INFO("11#@# %s(%d) enable voltage bin support with efuse: 0x%x\n",
		__func__, __LINE__, volbin_efuse_reg);
	volbin_efuse_reg = (volbin_efuse_reg >> SUSPEND_VB_USE_SHIFT) &
			    SUSPEND_VB_USE_MASK;
	if (volbin_efuse_reg < VOLBIN_EFUSE_VAL_ARR_SIZE)
		value = vlp_vb_efuse_val_arr[volbin_efuse_reg];
#endif

#ifdef MTK_AGING_FLAVOR_LOAD
	value -= SUSPEND_AGING_VAL_SHIFT;
	if (value > SUSPEND_AGING_VAL_DEFAULT)
		value = SUSPEND_AGING_VAL_DEFAULT;
	INFO("11#@# %s(%d) enable aging with value: %d\n",
		__func__, __LINE__, value);
#endif
	return value;
}

#ifdef MTK_SPM_PMIC_GS_DUMP
static void mt_spm_dump_pmic_gs(unsigned int cmd)
{
#ifdef MTK_SPM_PMIC_GS_DUMP_SUSPEND
	if (cmd & MT_RM_CONSTRAINT_ALLOW_AP_SUSPEND) { /* Suspend enter */
		mt_spm_pmic_gs_dump(SUSPEND, LP_MT6363);
		mt_spm_pmic_gs_dump(SUSPEND, LP_MT6373);
	}
#endif
	if (cmd & MT_RM_CONSTRAINT_ALLOW_VCORE_LP) {
		if (cmd & MT_RM_CONSTRAINT_ALLOW_BUS26M_OFF) { /* SODI3*/
#ifdef MTK_SPM_PMIC_GS_DUMP_SODI3
			mt_spm_pmic_gs_dump(SODI3, LP_MT6363);
			mt_spm_pmic_gs_dump(SODI3, LP_MT6373);
#endif
		} else { /* DPIDLE enter */
#ifdef MTK_SPM_PMIC_GS_DUMP_DPIDLE
			mt_spm_pmic_gs_dump(DPIDLE, LP_MT6363);
			mt_spm_pmic_gs_dump(DPIDLE, LP_MT6373);
#endif
		}
	}
}
#endif

int spm_lp_setting_init(void)
{
	uint8_t i, slvid, spmi_master;

	for (i = 0; i < ARRAY_SIZE(lp_pmic_slvid); i++) {
		slvid = lp_pmic_slvid[i];
		spmi_master = lp_pmic_spmi_master[i];
		lp_sdev[i] = get_spmi_device(spmi_master, slvid);
		if (!lp_sdev[i])
			return -ENODEV;
	}

	/* Disable RC8 Vcore off to improve latency
	 * Vcore on/off is controlled by spmfw
	 */
	pmic_slvid_buck_set_lp(MT6316, S8, VBUCK1, RC8,
			false, OP_MODE_LP, HW_OFF);

	/* Get suspend case vcore_sram sleep voltage */
	vcore_sram_suspend_vol = get_vcore_sram_suspend_vol();

#ifdef MTK_SPM_PMIC_GS_DUMP
	pmic_gs_dump_info.lp_sdev = lp_sdev;
	pmic_gs_dump_info.pmic_str = pmic_str;
	pmic_gs_dump_info.pmic_num = LP_PMIC_SLAVE_NUM;
#ifdef MTK_SPM_PMIC_GS_DUMP_SUSPEND
	pmic_gs_dump_info.scen_gs[SUSPEND].data = pmic_gs_suspend;
#endif
#ifdef MTK_SPM_PMIC_GS_DUMP_SODI3
	pmic_gs_dump_info.scen_gs[SODI3].data = pmic_gs_sodi3;
#endif
#ifdef MTK_SPM_PMIC_GS_DUMP_DPIDLE
	pmic_gs_dump_info.scen_gs[DPIDLE].data = pmic_gs_dpidle;
#endif
	return register_pmic_gs_info(&pmic_gs_dump_info);
#else
	return 0;
#endif
}

#ifdef MTK_SPM_PMIC_LP_SUPPORT
MTK_PLAT_SETUP_0_INIT(spm_lp_setting_init);
#endif

void set_vcore_lp_enable(bool enable)
{
	vcore_lp_enable = enable;
}

bool get_vcore_lp_enable(void)
{
	return vcore_lp_enable;
}

void set_vsram_lp_enable(bool enable)
{
	vcore_sram_lp_enable = enable;
}

bool get_vsram_lp_enable(void)
{
	return vcore_sram_lp_enable;
}

void set_vsram_lp_volt(unsigned int volt)
{
	/* allow 0.35V ~ 0.75V */
	if (volt < 56 || volt > 120)
		return;
	vcore_sram_suspend_vol = volt;
}

unsigned int get_vsram_lp_volt(void)
{
	return vcore_sram_suspend_vol;
}

int do_spm_low_power(enum SPM_PWR_TYPE type, unsigned int cmd)
{
	int ret = 0;
	unsigned char value = 0;
	unsigned int reg = 0;

	if (type == SPM_LP_ENTER) {
		/* enable VA12_2/VSRAM_CPUL HW_LP for suspend/idle */
		pmic_ldo_set_lp(MT6363, VA12_2, HW2, true, OP_MODE_LP, HW_LP);
		pmic_ldo_set_lp(MT6363, VSRAM_CPUL, HW2,
				true, OP_MODE_LP, HW_LP);

		if (cmd & MT_RM_CONSTRAINT_ALLOW_AP_SUSPEND) {
			/* Vcore Voltage setting is updated in sspm */
			/* SUSPEND:  MT6316-VP VBUCK1(VCORE) O2 LP mode */
			pmic_slvid_buck_set_lp(MT6316, S8, VBUCK1, HW2,
					vcore_lp_enable, OP_MODE_LP, HW_LP);

			/* SUSPEND: VBUCK4(VSRAM_CORE) O0 LP mode */
			pmic_buck_set_lp(MT6363, VBUCK4, HW0,
					vcore_sram_lp_enable,
					OP_MODE_LP, HW_LP);

			/* SUSPEND: VBUCK4(VSRAM_CORE) disable O2 LP mode v*/
			pmic_buck_set_lp(MT6363, VBUCK4, HW2,
					 false, OP_MODE_LP, HW_LP);

			reg = 0x1687; /* BUCK_VBUCK4_CON1 */

			if (cmd & MT_RM_CONSTRAINT_ALLOW_AP_PLAT_SUSPEND) {
				value = vcore_sram_suspend_vol;
				if (value < VSRAM_CORE_LOWBOUND ||
					value > VSRAM_CORE_0_75V) {
					INFO("Vsram_core voltage wrong\n");
					panic();
				}
			} else {
				value = VSRAM_CORE_0_55V;
			}

			ret = spmi_ext_register_writel(lp_sdev[LP_MT6363],
							reg, &value, 1);
			if (ret)
				INFO("BUCK(VSRAM_CORE) spmi write failed\n");

			/* SUSPEND:VIO18 HW2&(RC0/RC9) LP mode */
			if (cmd & MT_RM_CONSTRAINT_ALLOW_AP_PLAT_SUSPEND) {
				/* SUSPEND:VS1 HW2&RC9 normal mode */
				pmic_buck_set_lp(MT6363, VS1, HW2,
						 false, OP_MODE_LP, HW_LP);
				pmic_buck_set_lp(MT6363, VS1, RC9,
						 false, OP_MODE_MU, HW_ON);
				pmic_ldo_set_lp(MT6363, VIO18, HW2,
						 false, OP_MODE_LP, HW_LP);
				pmic_ldo_set_lp(MT6363, VIO18, RC9,
						 false, OP_MODE_MU, HW_ON);

				/* switch DIG18 to VIO18 for power saving */
				value = 0x1;
				reg = 0x53; /* MT6363 RG_VIO18_SWITCH_EN */
				ret =
				   spmi_ext_register_writel(lp_sdev[LP_MT6363],
							    reg, &value, 1);
				if (ret)
					INFO("MT6363 RG_VIO18 spmi failed\n");
				reg = 0x58; /* MT6373 RG_VIO18_SWITCH_EN */
				ret =
				   spmi_ext_register_writel(lp_sdev[LP_MT6373],
							    reg, &value, 1);
				if (ret)
					INFO("MT6373 RG_VIO18 spmi failed\n");
			}

		}

#ifdef MTK_SPM_PMIC_GS_DUMP
		mt_spm_dump_pmic_gs(cmd);
#endif
	} else {
		/* disable VA12_2/VSRAM_CPUL HW_LP for suspend/idle */
		pmic_ldo_set_lp(MT6363, VA12_2, HW2, false, OP_MODE_LP, HW_LP);
		pmic_ldo_set_lp(MT6363, VSRAM_CPUL, HW2,
				false, OP_MODE_LP, HW_LP);

		if (cmd & MT_RM_CONSTRAINT_ALLOW_AP_SUSPEND) {
			/* SUSPEND: MT6316-VP VBUCK1(VCORE) O2 LP mode */
			pmic_slvid_buck_set_lp(MT6316, S8, VBUCK1, HW2,
					vcore_lp_enable, OP_MODE_LP, HW_LP);

			/* Change to SODI3/DPIDLE:O2 LP mode */
			pmic_buck_set_lp(MT6363, VBUCK4, HW0,
					 false, OP_MODE_LP, HW_LP);

			/* Change to SODI3/DPIDLE */
			pmic_buck_set_lp(MT6363, VBUCK4, HW2,
					 true, OP_MODE_LP, HW_LP);

			/* Change to SODI3/DPIDLE BUCK4(VSRAM_CORE) */
			/* 0.75V SODI3/DPIDLE (Vout = 0V+0.00625V*code) */
			reg = 0x1687;
			value = VSRAM_CORE_0_75V;
			ret = spmi_ext_register_writel(lp_sdev[LP_MT6363],
							reg, &value, 1);
			if (ret)
				INFO("BUCK(VSRAM_CORE) spmi write failed\n");

			/* Change to SODI3/DPIDLE:VIO18 SW:ON */
			if (cmd & MT_RM_CONSTRAINT_ALLOW_AP_PLAT_SUSPEND) {
				/* Change to SODI3/DPIDLE:VS1 SW:ON mode */
				pmic_buck_set_lp(MT6363, VS1, HW2,
						 false, OP_MODE_LP, HW_LP);
				pmic_buck_set_lp(MT6363, VS1, RC9,
						 false, OP_MODE_MU, HW_ON);
				pmic_ldo_set_lp(MT6363, VIO18, HW2,
						 false, OP_MODE_LP, HW_LP);
				pmic_ldo_set_lp(MT6363, VIO18, RC9,
						 false, OP_MODE_MU, HW_ON);

				/* switch VIO18 to DIG18 for stability */
				value = 0x0;
				reg = 0x53; /* MT6363 RG_VIO18_SWITCH_EN */
				ret =
				   spmi_ext_register_writel(lp_sdev[LP_MT6363],
							    reg, &value, 1);
				if (ret)
					INFO("MT6363 RG_VIO18 spmi failed\n");
				reg = 0x58; /* MT6373 RG_VIO18_SWITCH_EN */
				ret =
				   spmi_ext_register_writel(lp_sdev[LP_MT6373],
							    reg, &value, 1);
				if (ret)
					INFO("MT6373 RG_VIO18 spmi failed\n");
			}

		}
	}
	return 0;
}
