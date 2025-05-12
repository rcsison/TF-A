/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <common/debug.h>
#include <lib/mmio.h>
#include <lib/spinlock.h>
#include <drivers/delay_timer.h>
#include "mtcmos.h"

#define SPM_PROJECT_CODE      0xB16

/* Define MTCMOS power control */
#define PWR_RST_B                       BIT(0)
#define PWR_ISO                         BIT(1)
#define PWR_ON                          BIT(2)
#define PWR_ON_2ND                      BIT(3)
#define PWR_CLK_DIS                     BIT(4)
#define SRAM_CKISO                      BIT(5)
#define SRAM_ISOINT_B                   BIT(6)
#define RTFF_SAVE                       BIT(24)
#define RTFF_NRESTORE                   BIT(25)
#define RTFF_CLK_DIS                    BIT(28)
#define PWR_ACK                         BIT(30)
#define PWR_ACK_2ND                     BIT(31)

#define SET_BUS_PROTECT		1
#define RELEASE_BUS_PROTECT	0

/* Define MTCMOS Bus Protect Mask */
#define UFS0_PROT_STEP1_0_MASK		((0x1 << 5))
#define UFS0_PROT_STEP1_0_ACK_MASK	((0x1 << 5))
#define UFS0_PROT_STEP2_0_MASK		((0x1 << 4))
#define UFS0_PROT_STEP2_0_ACK_MASK	((0x1 << 4))
#define UFS0_PROT_STEP3_0_MASK		((0x1 << 6))
#define UFS0_PROT_STEP3_0_ACK_MASK	((0x1 << 6))

/* Define Non-CPU SRAM Mask */
#define UFS0_SRAM_PDN				((1U << 8))
#define UFS0_SRAM_PDN_ACK			((1U << 12))

#define VLPCFG_REG_BASE				(0x1C00C000)

/* SPM REG */
#define POWERON_CONFIG_EN			(SPM_BASE + 0x000)
#define UFS0_PWR_CON				(SPM_BASE + 0x0E10)
#define UFS0_PHY_PWR_CON			(SPM_BASE + 0x0E14)

/* BUS REG */
#define PERISYS_PROTECT_EN_STA_0		(INFRACFG_AO_BASE + 0x0C80)
#define PERISYS_PROTECT_EN_STA_0_SET	(INFRACFG_AO_BASE + 0x0C84)
#define PERISYS_PROTECT_EN_STA_0_CLR	(INFRACFG_AO_BASE + 0x0C88)
#define PERISYS_PROTECT_RDY_STA_0		(INFRACFG_AO_BASE + 0x0C8C)
#define VLP_TOPAXI_PROTECTEN			(VLPCFG_REG_BASE + 0x0210)
#define VLP_TOPAXI_PROTECTEN_SET		(VLPCFG_REG_BASE + 0x0214)
#define VLP_TOPAXI_PROTECTEN_CLR		(VLPCFG_REG_BASE + 0x0218)
#define VLP_TOPAXI_PROTECTEN_STA1		(VLPCFG_REG_BASE + 0x0220)

enum {
	DBG_ID_UFS0 = 0,
	DBG_ID_UFS0_PHY = 1,
	DBG_ID_UFS0_BUS = 2,
	DBG_ID_NUM = 3,
};

#define ID_MADK   0xFF000000
#define STA_MASK  0x00F00000
#define STEP_MASK 0x000000FF

#define INCREASE_STEPS \
	do { \
		DBG_STEP++; \
	} while (0)

static int DBG_ID;
static int DBG_STA;
static int DBG_STEP;

static spinlock_t mtcmos_ufs0_lock;

static void dump_debug_reg(void)
{
	WARN("UFS0_PWR_CON=%08x\n", mmio_read_32(UFS0_PWR_CON));
	WARN("UFS0_PHY_PWR_CON=%08x\n", mmio_read_32(UFS0_PHY_PWR_CON));
	WARN("PERISYS_PROTECT_EN_STA_0=%08x\n", mmio_read_32(PERISYS_PROTECT_EN_STA_0));
	WARN("PERISYS_PROTECT_RDY_STA_0=%08x\n", mmio_read_32(PERISYS_PROTECT_RDY_STA_0));
	WARN("VLP_TOPAXI_PROTECTEN=%08x\n", mmio_read_32(VLP_TOPAXI_PROTECTEN));
	WARN("VLP_TOPAXI_PROTECTEN_STA1=%08x\n", mmio_read_32(VLP_TOPAXI_PROTECTEN_STA1));
}

static void ram_console_update(void)
{

	dump_debug_reg();

	WARN("%s %d MTCMOS hang at %s flow step %d\n",
				"[clkmgr]",
				DBG_ID,
				DBG_STA ? "BUS_SET":"BUS_RELEASE",
				DBG_STEP);
}

static int mtcmos_wait_for_state(uint32_t reg, uint32_t mask, bool is_set)
{
	uint32_t timeout = MTCMOS_TIMEOUT_US;
	uint32_t expect = is_set ? mask : 0;

	while ((mmio_read_32(reg) & mask) != expect) {
		timeout--;
		udelay(1);
		if (!timeout) {
			ram_console_update();
			return -ETIMEDOUT;
		}
	}
	INCREASE_STEPS;
	return 0;
}

static int spm_mtcmos_ctrl_ufs0_bus_prot(int state)
{
	DBG_ID = DBG_ID_UFS0_BUS;
	DBG_STA = state;
	DBG_STEP = 0;

	if (state == SET_BUS_PROTECT) {
		/* BUS Protect Set */
		mmio_write_32(VLP_TOPAXI_PROTECTEN_SET, UFS0_PROT_STEP1_0_MASK);
		if (mtcmos_wait_for_state(VLP_TOPAXI_PROTECTEN_STA1, UFS0_PROT_STEP1_0_ACK_MASK, true))
			return -ETIMEDOUT;
		mmio_write_32(PERISYS_PROTECT_EN_STA_0_SET, UFS0_PROT_STEP2_0_MASK);
		if (mtcmos_wait_for_state(PERISYS_PROTECT_RDY_STA_0, UFS0_PROT_STEP2_0_ACK_MASK, true))
			return -ETIMEDOUT;
		mmio_write_32(VLP_TOPAXI_PROTECTEN_SET, UFS0_PROT_STEP3_0_MASK);
		if (mtcmos_wait_for_state(VLP_TOPAXI_PROTECTEN_STA1, UFS0_PROT_STEP3_0_ACK_MASK, true))
			return -ETIMEDOUT;
	} else if (state == RELEASE_BUS_PROTECT) {
		/* BUS Protect Release */
		mmio_write_32(VLP_TOPAXI_PROTECTEN_CLR, UFS0_PROT_STEP3_0_MASK);
		mmio_write_32(PERISYS_PROTECT_EN_STA_0_CLR, UFS0_PROT_STEP2_0_MASK);
		mmio_write_32(VLP_TOPAXI_PROTECTEN_CLR, UFS0_PROT_STEP1_0_MASK);
	}
	return 0;
}

int spm_mtcmos_ctrl_ufs0(int state)
{
	int err = 0;
	static int rtff_save_flag;

	DBG_ID = DBG_ID_UFS0;
	DBG_STA = state;
	DBG_STEP = 0;

	spin_lock(&mtcmos_ufs0_lock);

	/* TINFO="enable SPM register control" */
	mmio_write_32(POWERON_CONFIG_EN, (SPM_PROJECT_CODE << 16) | (0x1 << 0));

	if (state == STA_POWER_DOWN) {
		/* BUS Protect Set */
		err = spm_mtcmos_ctrl_ufs0_bus_prot(SET_BUS_PROTECT);
		if (err) {
			spin_unlock(&mtcmos_ufs0_lock);
			return err;
		}
		/* MTCMOS POWER DOWN */
		/* TINFO="Set UFS0_SRAM_PDN = 1" */
		mmio_setbits_32(UFS0_PWR_CON, UFS0_SRAM_PDN);
		if (mtcmos_wait_for_state(UFS0_PWR_CON, UFS0_SRAM_PDN_ACK, true))
			return -ETIMEDOUT;
		/* RTFF SAVE */
		mmio_setbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
		mmio_setbits_32(UFS0_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
		rtff_save_flag = 1;
		/* TINFO="Set PWR_ISO = 1" */
		mmio_setbits_32(UFS0_PWR_CON, PWR_ISO);
		/* TINFO="Set PWR_CLK_DIS = 1" */
		mmio_setbits_32(UFS0_PWR_CON, PWR_CLK_DIS);
		/* TINFO="Set PWR_RST_B = 0" */
		mmio_clrbits_32(UFS0_PWR_CON, PWR_RST_B);
		/* TINFO="Set PWR_ON = 0" */
		mmio_clrbits_32(UFS0_PWR_CON, PWR_ON);
		/* TINFO="Set PWR_ON_2ND = 0" */
		mmio_clrbits_32(UFS0_PWR_CON, PWR_ON_2ND);
		/* TINFO="Wait until PWR_STATUS = 0 and PWR_STATUS_2ND = 0" */
		if (mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK, false))
			return -ETIMEDOUT;
		if (mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK_2ND, false))
			return -ETIMEDOUT;
	} else if (state == STA_POWER_ON) {
		/* MTCMOS POWER ON */
		/* TINFO="Set PWR_ON = 1" */
		mmio_setbits_32(UFS0_PWR_CON, PWR_ON);
		/* TINFO="Wait until PWR_STATUS = 1 */
		if (mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK, true))
			return -ETIMEDOUT;
		/* delay 50us */
		udelay(50);
		/* TINFO="Set PWR_ON_2ND = 1" */
		mmio_setbits_32(UFS0_PWR_CON, PWR_ON_2ND);
		/* TINFO="Wait until PWR_STATUS_2ND = 1" */
		if (mtcmos_wait_for_state(UFS0_PWR_CON, PWR_ACK_2ND, true))
			return -ETIMEDOUT;
		/* TINFO="Set PWR_CLK_DIS = 0" */
		mmio_clrbits_32(UFS0_PWR_CON, PWR_CLK_DIS);
		/* TINFO="Set PWR_ISO = 0" */
		mmio_clrbits_32(UFS0_PWR_CON, PWR_ISO);
		/* TINFO="Set PWR_RST_B = 1" */
		mmio_setbits_32(UFS0_PWR_CON,PWR_RST_B);
		/* TINFO="RTFF RESTORE" */
		if (rtff_save_flag) {
			/* RTFF RESTORE */
			mmio_setbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
			mmio_clrbits_32(UFS0_PWR_CON, RTFF_NRESTORE);
			mmio_setbits_32(UFS0_PWR_CON, RTFF_NRESTORE);
			mmio_clrbits_32(UFS0_PWR_CON, RTFF_CLK_DIS);
			rtff_save_flag = 0;
		}

		/* TINFO="Set UFS0_SRAM_PDN = 0" */
		mmio_clrbits_32(UFS0_PWR_CON, UFS0_SRAM_PDN);
		/* TINFO="Wait until UFS0_SRAM_PDN_ACK = 0" */
		if (mtcmos_wait_for_state(UFS0_PWR_CON, UFS0_SRAM_PDN_ACK, false))
			return -ETIMEDOUT;
		/* BUS Protect Release */
		spm_mtcmos_ctrl_ufs0_bus_prot(RELEASE_BUS_PROTECT);
	}

	spin_unlock(&mtcmos_ufs0_lock);
	return err;
}

int spm_mtcmos_ctrl_ufs0_phy(int state)
{
	int err = 0;
	static int rtff_save_flag;

	DBG_ID = DBG_ID_UFS0_PHY;
	DBG_STA = state;
	DBG_STEP = 0;

	spin_lock(&mtcmos_ufs0_lock);

	/* TINFO="enable SPM register control" */
	mmio_write_32(POWERON_CONFIG_EN, (SPM_PROJECT_CODE << 16) | (0x1 << 0));

	if (state == STA_POWER_DOWN) {
		/* STA_POWER_DOWN */
		/* RTFF SAVE */
		mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
		mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_SAVE);
		mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
		rtff_save_flag = 1;
		/* TINFO="Set PWR_ISO = 1" */
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_ISO);

		/* TINFO="Set RTFF delay 1us" */
		udelay(1);

		/* TINFO="Set PWR_CLK_DIS = 1" */
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_CLK_DIS);
		/* TINFO="Set PWR_RST_B = 0" */
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_RST_B);
		/* TINFO="Set PWR_ON = 0" */
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_ON);
		/* TINFO="Set PWR_ON_2ND = 0" */
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_ON_2ND);
		/* TINFO="Wait until PWR_STATUS = 0 and PWR_STATUS_2ND = 0" */
		if (mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK, false))
			return -ETIMEDOUT;
		if (mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK_2ND, false))
			return -ETIMEDOUT;
	} else if (state == STA_POWER_ON) {
		/* STA_POWER_ON */
		/* TINFO="Set PWR_ON = 1" */
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_ON);
		/* TINFO="Wait until PWR_STATUS = 1 */
		if (mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK, true))
			return -ETIMEDOUT;
		/* delay 50us */
		udelay(50);
		/* TINFO="Set PWR_ON_2ND = 1" */
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_ON_2ND);
		/* TINFO="Wait until PWR_STATUS_2ND = 1" */
		if (mtcmos_wait_for_state(UFS0_PHY_PWR_CON, PWR_ACK_2ND, true))
			return -ETIMEDOUT;
		/* TINFO="Set PWR_CLK_DIS = 0" */
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_CLK_DIS);
		/* TINFO="Set PWR_ISO = 0" */
		mmio_clrbits_32(UFS0_PHY_PWR_CON, PWR_ISO);

		/* TINFO="Set RTFF delay 10us" */
		udelay(10);

		/* TINFO="Set PWR_RST_B = 1" */
		mmio_setbits_32(UFS0_PHY_PWR_CON, PWR_RST_B);
		/* TINFO="RTFF RESTORE" */
		if (rtff_save_flag) {
			/* RTFF RESTORE */
			mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
			mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_NRESTORE);
			mmio_setbits_32(UFS0_PHY_PWR_CON, RTFF_NRESTORE);
			mmio_clrbits_32(UFS0_PHY_PWR_CON, RTFF_CLK_DIS);
			rtff_save_flag = 0;
		}
	}

	spin_unlock(&mtcmos_ufs0_lock);
	return err;
}
