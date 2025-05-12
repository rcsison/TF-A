/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MTCMOS_CTRL_H
#define MTCMOS_CTRL_H

#include <platform_def.h>

#define MODULE_TAG "[MTCMOS_CTRL]"

#define ETIMEDOUT	25

#define MTCMOS_REG_SIZE				(0x1000)
#define MTCMOS_TIMEOUT_US			500

enum mtcmos_state {
	STA_POWER_DOWN,
	STA_POWER_ON,
};

int spm_mtcmos_ctrl_ufs0(int state);
int spm_mtcmos_ctrl_ufs0_phy(int state);
#endif
