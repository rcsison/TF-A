/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PMIC_WRAP_INIT_H
#define PMIC_WRAP_INIT_H

#include <platform_def.h>

#define PWRAP_DEBUG				0

/*******************macro for regsister@PWRAP *******************************/
#define PMIF_SPI_BASE				(0x1CC04000)
#define PWRAP_REG_BASE				(0x1C013000)
#define PWRAP_WRAP_EN				(PWRAP_REG_BASE + 0x14)

/*******************macro for regsister@PMIC *******************************/
#define PMIC_REG_BASE				(0x0000)
#define PWRAP_SIZE				(0x1000)
#define DEW_READ_TEST				(PMIC_REG_BASE + 0x040e)
#define DEW_WRITE_TEST				(PMIC_REG_BASE + 0x0410)

#define PMIF_SPI_SWINF_NO			2
#define PMIF_SPI_PMIF_SWINF_0_ACC		(PMIF_SPI_BASE + 0x800)
#define PMIF_SPI_PMIF_SWINF_0_WDATA_31_0	(PMIF_SPI_BASE + 0x804)
#define PMIF_SPI_PMIF_SWINF_0_RDATA_31_0	(PMIF_SPI_BASE + 0x814)
#define PMIF_SPI_PMIF_SWINF_0_VLD_CLR		(PMIF_SPI_BASE + 0x824)
#define PMIF_SPI_PMIF_SWINF_0_STA		(PMIF_SPI_BASE + 0x828)

#endif /* PMIC_WRAP_INIT_H */
