/*
 * Copyright (c) 2024, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdint.h>

#include <common/debug.h>
#include <drivers/delay_timer.h>
#include <lib/mmio.h>
#include <lib/spinlock.h>
#include <mtcmos.h>
#include <platform_def.h>

#define SPM_PROJECT_CODE	0xB16

#define PWR_RST_B	BIT(0)
#define PWR_ISO		BIT(1)
#define PWR_ON		BIT(2)
#define PWR_ON_2ND	BIT(3)
#define PWR_CLK_DIS	BIT(4)
#define RTFF_SAVE	BIT(24)
#define RTFF_NRESTORE	BIT(25)
#define RTFF_CLK_DIS	BIT(26)
#define RTFF_SAVE_FLAG	BIT(27)
#define PWR_ACK		BIT(30)
#define PWR_ACK_2ND	BIT(31)

#define UFS0_SRAM_PDN		BIT(8)
#define UFS0_SRAM_PDN_ACK	BIT(12)

#define POWERON_CONFIG_EN	(SPM_BASE + 0x0)
#define UFS0_PWR_CON		(SPM_BASE + 0xE2C)
#define UFS0_PHY_PWR_CON	(SPM_BASE + 0xE30)

#define SPM_BUS_PROTECT_EN_SET		(SPM_BASE + 0x90DC)
#define SPM_BUS_PROTECT_EN_CLR		(SPM_BASE + 0x90E0)
#define SPM_BUS_PROTECT_CG_EN_SET	(SPM_BASE + 0x90F4)
#define SPM_BUS_PROTECT_CG_EN_CLR	(SPM_BASE + 0x90F8)
#define SPM_BUS_PROTECT_RDY_STA		(SPM_BASE + 0x9208)

#define UFS0_PROT_STEP1_MASK		BIT(11)
#define UFS0_PHY_PROT_STEP1_MASK	BIT(12)

#define SET_BUS_PROTECT		1
#define RELEASE_BUS_PROTECT	0

#define MTCMOS_TIMEOUT_US	500

#define ETIMEDOUT	25

static spinlock_t mtcmos_ctrl_lock;

static inline bool mtcmos_is_setclr_state(uint32_t reg, uint32_t mask, bool is_set)
{
	if (is_set)
		return (mmio_read_32(reg) & mask) == mask;
	else
		return !(mmio_read_32(reg) & mask);
}

static int mtcmos_wait_for_state(uint32_t reg, uint32_t mask, bool is_set)
{
	uint32_t retry = MTCMOS_TIMEOUT_US;

	while (retry && !mtcmos_is_setclr_state(reg, mask, is_set)) {
		retry--;
		udelay(1);
	}

	if (!retry) {
		ERROR("%s(0x%x, 0x%x, %d) timeout, reg_val=0x%x\n",
		      __func__, reg, mask, is_set, mmio_read_32(reg));
		return -ETIMEDOUT;
	}

	return 0;
}

static int spm_mtcmos_ctrl_ufs0_bus_prot(int state)
{
	mmio_write_32(SPM_BUS_PROTECT_CG_EN_SET, UFS0_PROT_STEP1_MASK);

	if (state == SET_BUS_PROTECT) {
		mmio_write_32(SPM_BUS_PROTECT_EN_SET, UFS0_PROT_STEP1_MASK);
		if (mtcmos_wait_for_state(SPM_BUS_PROTECT_RDY_STA, UFS0_PROT_STEP1_MASK, true))
			return -ETIMEDOUT;
	} else if (state == RELEASE_BUS_PROTECT) {
		mmio_write_32(SPM_BUS_PROTECT_EN_CLR, UFS0_PROT_STEP1_MASK);
	}

	mmio_write_32(SPM_BUS_PROTECT_CG_EN_CLR, UFS0_PROT_STEP1_MASK);

	return 0;
}

static int spm_mtcmos_ctrl_ufs0_phy_bus_prot(int state)
{
	mmio_write_32(SPM_BUS_PROTECT_CG_EN_SET, UFS0_PHY_PROT_STEP1_MASK);

	if (state == SET_BUS_PROTECT) {
		mmio_write_32(SPM_BUS_PROTECT_EN_SET, UFS0_PHY_PROT_STEP1_MASK);
		if (mtcmos_wait_for_state(SPM_BUS_PROTECT_RDY_STA, UFS0_PHY_PROT_STEP1_MASK, true))
			return -ETIMEDOUT;
	} else if (state == RELEASE_BUS_PROTECT) {
		mmio_write_32(SPM_BUS_PROTECT_EN_CLR, UFS0_PHY_PROT_STEP1_MASK);
	}

	mmio_write_32(SPM_BUS_PROTECT_CG_EN_CLR, UFS0_PHY_PROT_STEP1_MASK);

	return 0;
}

int spm_mtcmos_ctrl_ufs0(enum mtcmos_state state)
{
	int ret = 0;

	spin_lock(&mtcmos_ctrl_lock);

	mmio_write_32(POWERON_CONFIG_EN, (SPM_PROJECT_CODE << 16) | BIT(0));

	if (state == STA_POWER_DOWN) {
		ret = spm_mtcmos_ctrl_ufs0_bus_prot(SET_BUS_PROTECT);
		if (ret)
			goto exit;

		mmio_setbits_32(UFS0_PWR_CON, UFS0_SRAM_PDN);
		ret = mtcmos_wait_for_state(UFS0_PWR_CON, UFS0_SRAM_PDN_ACK, true);
		if (ret)
			goto exit;

		mmio_setbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
		mmio_setbits_32(UFS0_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
		mmio_setbits_32(UFS0_PWR_CON, RTFF_SAVE_FLAG);

		mmio_setbits_32(UFS0_PWR_CON, PWR_ISO);
		mmio_setbits_32(UFS0_PWR_CON, PWR_CLK_DIS);
		mmio_clrbits_32(UFS0_PWR_CON, PWR_RST_B);

		mmio_clrbits_32(UFS0_PWR_CON, PWR_ON);
		ret = mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK, false);
		if (ret)
			goto exit;

		mmio_clrbits_32(UFS0_PWR_CON, PWR_ON_2ND);
		ret = mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK_2ND, false);
		if (ret)
			goto exit;
	} else if (state == STA_POWER_ON) {
		mmio_setbits_32(UFS0_PWR_CON, PWR_ON);
		ret = mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK, true);
		if (ret)
			goto exit;

		udelay(50);

		mmio_setbits_32(UFS0_PWR_CON, PWR_ON_2ND);
		ret = mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK_2ND, true);
		if (ret)
			goto exit;

		mmio_clrbits_32(UFS0_PWR_CON, PWR_CLK_DIS);
		mmio_clrbits_32(UFS0_PWR_CON, PWR_ISO);
		mmio_setbits_32(UFS0_PWR_CON, PWR_RST_B);

		if ((mmio_read_32(UFS0_PWR_CON) & RTFF_SAVE_FLAG) == RTFF_SAVE_FLAG) {
			mmio_setbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
			mmio_clrbits_32(UFS0_PWR_CON, RTFF_NRESTORE);
			mmio_setbits_32(UFS0_PWR_CON, RTFF_NRESTORE);
			mmio_clrbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
		}

		mmio_clrbits_32(UFS0_PWR_CON, UFS0_SRAM_PDN);
		ret = mtcmos_wait_for_state(UFS0_PWR_CON, UFS0_SRAM_PDN_ACK, false);
		if (ret)
			goto exit;

		spm_mtcmos_ctrl_ufs0_bus_prot(RELEASE_BUS_PROTECT);
	}

exit:
	spin_unlock(&mtcmos_ctrl_lock);
	return ret;
}

int spm_mtcmos_ctrl_ufs0_phy(enum mtcmos_state state)
{
	int ret = 0;

	spin_lock(&mtcmos_ctrl_lock);

	mmio_write_32(POWERON_CONFIG_EN, (SPM_PROJECT_CODE << 16) | BIT(0));

	if (state == STA_POWER_DOWN) {
		ret = spm_mtcmos_ctrl_ufs0_phy_bus_prot(SET_BUS_PROTECT);
		if (ret)
			goto exit;

		mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
		mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
		mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_SAVE_FLAG);

		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_ISO);
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_CLK_DIS);
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_RST_B);

		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_ON);
		ret = mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK, false);
		if (ret)
			goto exit;

		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_ON_2ND);
		ret = mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK_2ND, false);
		if (ret)
			goto exit;
	} else if (state == STA_POWER_ON) {
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_ON);
		ret = mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK, true);
		if (ret)
			goto exit;

		udelay(50);

		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_ON_2ND);
		ret = mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK_2ND, true);
		if (ret)
			goto exit;

		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_CLK_DIS);
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_ISO);
		udelay(10);
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_RST_B);
		if ((mmio_read_32(UFS0_PHY_PWR_CON) & RTFF_SAVE_FLAG) == RTFF_SAVE_FLAG) {
			mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
			mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_NRESTORE);
			mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_NRESTORE);
			mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
		}

		spm_mtcmos_ctrl_ufs0_phy_bus_prot(RELEASE_BUS_PROTECT);
	}

exit:
	spin_unlock(&mtcmos_ctrl_lock);
	return ret;
}
