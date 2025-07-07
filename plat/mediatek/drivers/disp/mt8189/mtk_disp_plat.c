/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <mtk_disp_priv.h>
#include <mtk_mmap_pool.h>
#include <platform_def.h>

#define SECURITY0		(0)
#define SECURITY1		(1)
#define SECURITY2		(2)
#define SHADOW		(3)
#define CROSSBAR		(4)
#define CG_BIT		(5)

/* disp config */
#define MMSYS_SEC_DIS_0	(0xa00)
#define MMSYS_SEC_DIS_1	(0xa04)
#define MMSYS_SEC_DIS_2	(0xa08)
#define MMSYS_SHADOW	(0xc00)
#define MMSYS_CB_CON	(0xc0c)
#define MMSYS_CG_CON	(0x110)

static struct mtk_disp_config mt8189_disp_cfg[] = {
	[SECURITY0] =
		DISP_CFG_ENTRY(MMSYS_CONFIG_BASE + MMSYS_SEC_DIS_0, 0xffffffff),
	[SECURITY1] =
		DISP_CFG_ENTRY(MMSYS_CONFIG_BASE + MMSYS_SEC_DIS_1, 0xffffffff),
	[SECURITY2] =
		DISP_CFG_ENTRY(MMSYS_CONFIG_BASE + MMSYS_SEC_DIS_2, 0xffffffff),
	[SHADOW] =
		DISP_CFG_ENTRY(MMSYS_CONFIG_BASE + MMSYS_SHADOW, 0x1),
	[CROSSBAR] =
		DISP_CFG_ENTRY(MMSYS_CONFIG_BASE + MMSYS_CB_CON, 0x00FF0000),
	[CG_BIT] =
		DISP_CFG_ENTRY(MMSYS_CONFIG_BASE + MMSYS_CG_CON, 0x10000),
};

struct mtk_disp_config *g_disp_cfg = &mt8189_disp_cfg[0];
