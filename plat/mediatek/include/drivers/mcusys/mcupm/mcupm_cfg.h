/*
 * Copyright (c) 2024, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MCUPM_CFG_H
#define MCUPM_CFG_H

#if defined(MCUPM_VERSION_v1)

#define CPU_EB_MBOX3_OFFSET		(0xCE0)

#elif defined(MCUPM_VERSION_v2)

#define CPU_EB_MBOX3_OFFSET		(0x7E0)
#define CPU_EB_MCUSYS_CNT_OFST		(0x944)

#elif defined(MCUPM_VERSION_v3)

/* MCDI handshake mbox offset */
#define CPU_EB_MBOX3_OFFSET		(0x7E0)

/* MCDI mcusys off count offset */
#define CPU_EB_MCUSYS_CNT_OFST		(0xE44)

/* Ready for retention status (idlo/ses/brisket...) register for CPUs */
#define CPU_EB_RET_STA_OFFSET		(0x350)

#endif

#endif /* MCUPM_CFG_H */
