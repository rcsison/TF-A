/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdbool.h>

#include <lib/mmio.h>
#include <platform_def.h>

#include "../version/cond_check/inc/mt_spm_cond.h"
#include "../version/pmic_wrap/inc/mt_spm_pmic_wrap.h"
#include "mt_plat_spm_setting.h"
#include "mt_spm.h"
#include "mt_spm_internal.h"
#include "mt_spm_reg.h"

static struct plat_pll_cond_info pll_info[] = {
	/*pll_addr, pll_mask, pll_bit_set */
	{0,	0,	PLL_BIT_MAX},
};

static struct plat_cond_info_t plat_cond_info = {
	.pll_cond_table = pll_info,
};

void plat_spm_cond_init(void)
{
	register_plat_cond_info(&plat_cond_info);
}

/*
 * BIT Operation
 */
#define _BIT_(_bit_)			(unsigned int)(1 << (_bit_))
#define _BITS_(_bits_, _val_) \
	((((unsigned int) -1 >> (31 - ((1) ? _bits_))) & \
	~((1U << ((0) ? _bits_)) - 1)) & \
	((_val_) << ((0) ? _bits_)))

#define _BITMASK_(_bits_) \
	(((unsigned int) -1 >> (31 - ((1) ? _bits_))) & \
	~((1U << ((0) ? _bits_)) - 1))

#define _GET_BITS_VAL_(_bits_, _val_) \
	(((_val_) & (_BITMASK_(_bits_))) >> ((0) ? _bits_))

/*
 * PMIC_WRAP
 */
#define VCORE_BASE_UV 0 /* PMIC MT6316 */
#ifdef MT8196_VCORE_SUPPORT
#define VOLT_TO_PMIC_VAL(volt)	(((volt) - VCORE_BASE_UV + 625 - 1) / 625)
#else
#define VOLT_TO_PMIC_VAL(volt)	(((volt) - VCORE_BASE_UV + 500 - 1) / 500)
#endif
#define PMIC_VAL_TO_VOLT(pmic)	(((pmic) * 500) + VCORE_BASE_UV)

#define NR_PMIC_WRAP_CMD (NR_IDX_ALL)
#define MAX_RETRY_COUNT (100)
#define SPM_DATA_SHIFT (16)

#ifdef MT8196_VCORE_SUPPORT
/* MT6319 */
#define MT6319_TOP_VRCTL_VOSEL_VBUCK1	(0x1449)
#else
/* MT6316 */
#define MT6316_TOP_VRCTL_VOSEL_VBUCK1	(0x1448)
#endif

static struct pmic_wrap_cmd_setting cmd_table[NR_PMIC_WRAP_CMD] = {
#ifdef MT8196_VCORE_SUPPORT
	{(uint32_t)SPM_PWRAP_CMD0, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(60000))},
	{(uint32_t)SPM_PWRAP_CMD1, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(60000))},
	{(uint32_t)SPM_PWRAP_CMD2, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(62500))},
	{(uint32_t)SPM_PWRAP_CMD3, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(67500))},
	{(uint32_t)SPM_PWRAP_CMD4, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(75000))},
	{(uint32_t)SPM_PWRAP_CMD5, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(75000))},
	{(uint32_t)SPM_PWRAP_CMD6, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(85000))},
	{(uint32_t)SPM_PWRAP_CMD7, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(85000))},
	{(uint32_t)SPM_PWRAP_CMD8, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(85000))},
	{(uint32_t)SPM_PWRAP_CMD9, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(57500))},
	{(uint32_t)SPM_PWRAP_CMD10, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(60000))},
	{(uint32_t)SPM_PWRAP_CMD11, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(65000))},
	{(uint32_t)SPM_PWRAP_CMD12, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(72500))},
	{(uint32_t)SPM_PWRAP_CMD13, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(85000))},
	{(uint32_t)SPM_PWRAP_CMD14, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(85000))},

#else
	{(uint32_t)SPM_PWRAP_CMD0, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(57500))},
	{(uint32_t)SPM_PWRAP_CMD1, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(57500))},
	{(uint32_t)SPM_PWRAP_CMD2, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(60000))},
	{(uint32_t)SPM_PWRAP_CMD3, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(65000))},
	{(uint32_t)SPM_PWRAP_CMD4, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(72500))},
	{(uint32_t)SPM_PWRAP_CMD5, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(72500))},
	{(uint32_t)SPM_PWRAP_CMD6, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(82500))},
	{(uint32_t)SPM_PWRAP_CMD7, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(87500))},
	{(uint32_t)SPM_PWRAP_CMD8, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(87500))},
	{(uint32_t)SPM_PWRAP_CMD9, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(57500))},
	{(uint32_t)SPM_PWRAP_CMD10, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(60000))},
	{(uint32_t)SPM_PWRAP_CMD11, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(65000))},
	{(uint32_t)SPM_PWRAP_CMD12, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(72500))},
	{(uint32_t)SPM_PWRAP_CMD13, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(82500))},
	{(uint32_t)SPM_PWRAP_CMD14, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(87500))},
#endif
	{(uint32_t)SPM_PWRAP_CMD15, 0x1441, 1},			/* VCORE ON */
	{(uint32_t)SPM_PWRAP_CMD16, 0x1442, 1},			/* VCORE OFF */
#ifdef MT8196_VCORE_SUPPORT
	{(uint32_t)SPM_PWRAP_CMD17, MT6319_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(75000))},
#else
	{(uint32_t)SPM_PWRAP_CMD17, MT6316_TOP_VRCTL_VOSEL_VBUCK1,
					_BITS_(7:0, VOLT_TO_PMIC_VAL(75000))},
#endif
	{(uint32_t)SPM_PWRAP_CMD18, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD19, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD20, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD21, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD22, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD23, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD24, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD25, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD26, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD27, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD28, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD29, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD30, 0, 0},		/* spare CMD */
	{(uint32_t)SPM_PWRAP_CMD31, 0, 0},		/* spare CMD */
};

static struct pmic_wrap_phase_setting phase_table[NR_PMIC_WRAP_PHASE] = {
	{
	.cmd = cmd_table,
	.nr_idx = NR_IDX_ALL,
	},
};

static struct pmic_wrap_setting pmic_wrap_table = {
	.phase = phase_table,
	.phase_nr_idx = NR_PMIC_WRAP_PHASE,
};

void plat_spm_pmic_wrap_init(void)
{
	mt_spm_pmic_wrap_set_table(&pmic_wrap_table);
	mt_spm_pmic_wrap_set_phase(PMIC_WRAP_PHASE_ALLINONE);
}
#define PMIC_WRAP_REG_1		0x3E8
#define PMIC_WRAP_REG_STEP	0x4
#define PMIC_WRAP_REG_2		0xC28
#define PMIC_WRAP_REG_3		0xF54

#ifndef MTK_PLAT_SPM_PMIC_WRAP_DUMP_UNSUPPORT
void mt_spm_dump_pmic_warp_reg(void)
{
	uint32_t temp;
	uint32_t i;

	for (i = 0; i <= PMIC_WRAP_REG_1; i += PMIC_WRAP_REG_STEP) {
		temp = mmio_read_32(PMIC_WRAP_BASE + i);
		NOTICE("#@# pmic_wrap_reg(0x%x) = 0x%x\n", i, temp);
	}

	for (i = 0xC00; i <= PMIC_WRAP_REG_2; i += PMIC_WRAP_REG_STEP) {
		temp = mmio_read_32(PMIC_WRAP_BASE + i);
		NOTICE("#@# pmic_wrap_reg(0x%x) = 0x%x\n", i, temp);
	}

	for (i = 0xF00; i <= PMIC_WRAP_REG_3; i += PMIC_WRAP_REG_STEP) {
		temp = mmio_read_32(PMIC_WRAP_BASE + i);
		NOTICE("#@# pmic_wrap_reg(0x%x) = 0x%x\n", i, temp);
	}
}
#endif
