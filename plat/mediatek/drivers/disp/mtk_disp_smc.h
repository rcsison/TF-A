/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MTK_DISP_SMC_H
#define MTK_DISP_SMC_H

u_register_t mtk_disp_handler(u_register_t x1, u_register_t x2,
			      u_register_t x3, u_register_t x4,
			      void *handle, struct smccc_res *smccc_ret);
#endif
