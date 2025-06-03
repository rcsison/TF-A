/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MT_SPM_H
#define MT_SPM_H

#include <stdint.h>
#include <stdio.h>

//#include <drivers/el3_uptime.h> //temp patch by Kun for build pass
#include <lib/pm/mtk_pm.h>
#include <lpm_v2/mt_lp_rq.h>



#ifdef __GNUC__
#define spm_likely(x)	__builtin_expect(!!(x), 1)
#define spm_unlikely(x)	__builtin_expect(!!(x), 0)
#else
#define spm_likely(x)	(x)
#define spm_unlikely(x)	(x)
#endif

#define CLK_SCP_CFG_0   (CKSYS_BASE + 0x200)
#define CLK_SCP_CFG_1   (CKSYS_BASE + 0x210)
#define INFRA_BUS_DCM_CTRL   (INFRACFG_AO_BASE + 0x070)
#define RG_AXI_DCM_DIS_EN    BIT(21)
#define RG_PLLCK_SEL_NO_SPM  BIT(22)

//temp patch by Kun for build pass
#define MT_SPM_TIME_GET(tm)	({ (tm) = el3_uptime(); })
//#define MT_SPM_TIME_GET(tm)	({ (tm) = 0; })
//temp patch by Kun for build pass --end

#define SPM_FW_NO_RESUME 1
#define MCUSYS_MTCMOS_ON 0
#define WAKEUP_LOG_ON	 0
#define PMIC_ONLV	 1

#define MT_SPM_USING_SRCLKEN_RC
/* SPM extern operand definition */
#define MT_SPM_EX_OP_CLR_26M_RECORD		BIT(0)
#define MT_SPM_EX_OP_SET_WDT			BIT(1)
#define MT_SPM_EX_OP_NON_GENERIC_RESOURCE_REQ	BIT(2)
#define MT_SPM_EX_OP_SET_SUSPEND_MODE		BIT(3)
#define MT_SPM_EX_OP_SET_IS_ADSP		BIT(4)
#define MT_SPM_EX_OP_SRCLKEN_RC_BBLPM		BIT(5)
#define MT_SPM_EX_OP_HW_S1_DETECT		BIT(6)
#define MT_SPM_EX_OP_TRACE_LP			BIT(7)
#define MT_SPM_EX_OP_TRACE_SUSPEND		BIT(8)
#define MT_SPM_EX_OP_TRACE_TIMESTAMP_EN		BIT(9)
#define MT_SPM_EX_OP_TIME_CHECK			BIT(10)
#define MT_SPM_EX_OP_TIME_OBS			BIT(11)
#define MT_SPM_EX_OP_SET_IS_USB_HEADSET		BIT(12)
#define MT_SPM_EX_OP_SET_IS_FM_AUDIO		BIT(13)
#define MT_SPM_EX_OP_DEVICES_SAVE		BIT(14)
#define MT_SPM_EX_OP_DISABLE_VCORE_LP		BIT(15)


#define MT_BUS26M_EXT_LP_26M_ON_MODE (MT_SPM_EX_OP_SET_IS_ADSP\
					| MT_SPM_EX_OP_SET_IS_FM_AUDIO)

#define MT_VCORE_EXT_LP_VCORE_ON_MODE (MT_SPM_EX_OP_SET_IS_ADSP\
					| MT_SPM_EX_OP_SET_IS_USB_HEADSET\
					| MT_SPM_EX_OP_SET_IS_FM_AUDIO)


/* EN SPM INFRA DEBUG OUT */
#define DEBUGSYS_DEBUG_EN_REG (DBGSYS_DEM_BASE + 0x94)

/* INFRA_AO_DEBUG_CON */
#define INFRA_AO_DBG_CON0 (INFRACFG_AO_BASE + 0x500)
#define INFRA_AO_DBG_CON1 (INFRACFG_AO_BASE + 0x504)
#define INFRA_AO_DBG_CON2 (INFRACFG_AO_BASE + 0x508)
#define INFRA_AO_DBG_CON3 (INFRACFG_AO_BASE + 0x50C)

/* AP_MDSRC_REQ MD 26M ON settle time (3ms) */
#define AP_MDSRC_REQ_MD_26M_SETTLE	3

/* Setting the SPM settle time*/
#define SPM_SYSCLK_SETTLE       0x60FE	/* 1685us */

/* Setting the SPM req/ack time*/
#define SPM_ACK_TIMEOUT_US	1000

/* Settine the firmware status check for SPM PC */
#define SPM_PC_CHECKABLE

enum {
	SPM_ARGS_SPMFW_IDX_KICK = 0,
	SPM_ARGS_SPMFW_INIT,
	SPM_ARGS_SUSPEND,
	SPM_ARGS_SUSPEND_FINISH,
	SPM_ARGS_SODI,
	SPM_ARGS_SODI_FINISH,
	SPM_ARGS_DPIDLE,
	SPM_ARGS_DPIDLE_FINISH,
	SPM_ARGS_PCM_WDT,
	SPM_ARGS_SUSPEND_CALLBACK,
	SPM_ARGS_HARDWARE_CG_CHECK,
	SPM_ARGS_NUM,
};

typedef enum {
	WR_NONE = 0,
	WR_UART_BUSY,
	WR_ABORT,
	WR_PCM_TIMER,
	WR_WAKE_SRC,
	WR_DVFSRC,
	WR_TWAM,
	WR_PMSR,
	WR_SPM_ACK_CHK,
	WR_UNKNOWN,
} wake_reason_t;

struct pwr_ctrl;

void spm_set_irq_num(uint32_t num);
struct mt_lp_resource_user *get_spm_res_user(void);
int spm_boot_init(void);
void spm_irq0_handler(uint64_t x1, uint64_t x2);
void spm_dvfsfw_init(uint64_t boot_up_opp, uint64_t dram_issue);
/* Support by bl31_plat_setup.c */
uint32_t is_abnormal_boot(void);

#endif /* MT_SPM_H */
