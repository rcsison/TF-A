/*
 * Copyright (c) 2022, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef DISP_PRIV_H
#define DISP_PRIV_H

#include <common/debug.h>
#include <lib/mmio.h>
#include <mtk_sip_svc.h>

#define DISP_CFG_ENTRY(bs, mask)			\
	{ .base = (bs), .sec_disable_msk = (mask)}

struct mtk_disp_config {
	uint32_t base;
	uint32_t sec_disable_msk;
};

enum DISP_ATF_CMD {
	DISP_ATF_CMD_CONFIG_DISP_CONFIG,
	DISP_ATF_CMD_COUNT,
};

/* secure disp is used */
extern struct mtk_disp_config *g_disp_cfg;

#endif	/* DISP_PRIV_H */
