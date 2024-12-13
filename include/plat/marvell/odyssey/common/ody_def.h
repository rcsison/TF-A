/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_DEF_H__
#define __ODY_DEF_H__

#include <platform_def.h>
#include <arch.h>
#include <plat/common/common_def.h>
#include <lib/xlat_tables/xlat_tables_v2.h>

#define ODYPARTNUM		0xBF

/*******************************************************************************
 * Declarations and constants to access the mailboxes safely. Each mailbox is
 * aligned on the biggest cache line size in the platform. This is known only
 * to the platform as it might have a combination of integrated and external
 * caches. Such alignment ensures that two maiboxes do not sit on the same cache
 * line at any cache level. They could belong to different cpus/clusters &
 * get written while being protected by different locks causing corruption of
 * a valid mailbox address.
 ******************************************************************************/
#define CACHE_WRITEBACK_SHIFT   6
#define CACHE_WRITEBACK_SHIFT_INTERNAL   7
#define CACHE_WRITEBACK_GRANULE (1 << CACHE_WRITEBACK_SHIFT)
#define CACHE_WRITEBACK_GRANULE_INTERNAL (1 << CACHE_WRITEBACK_SHIFT_INTERNAL)

#define MAX_ODY_ECAM		1
#define MAX_ODY_IOBN		5
#define MAX_ODY_MPI		2
#define MAX_ODY_SMMU		4
#define MAX_ODY_PEM		16
#define MAX_ODY_UAA		8

#define MAX_GPIO_INTERRUPTS	64

/* Odyssey supports 2 bus and 4 CS signals */
#define MAX_SPI_BUS			2
#define MAX_SPI_CS			4

/* IO DEVICES */
#define MAX_IO_DEVICES			8
#define MAX_IO_HANDLES			8

/* Physical address bits */
#define PHY_ADDR_SIZE_SHIFT		48
#define PLAT_PHY_ADDR_SPACE_SIZE	(1ull << PHY_ADDR_SIZE_SHIFT)

#define VIRT_ADDR_SIZE_SHIFT		48
#define PLAT_VIRT_ADDR_SPACE_SIZE	(1ull << VIRT_ADDR_SIZE_SHIFT)

#define MAX_MMAP_REGIONS		1024
#define MAX_XLAT_TABLES			512

#define ODYSSEY_SYSCNT_FREQ		(1000 * 1000 * 1000)
#define ODYSSEY_SYSCNT_FREQ_IN_MHZ	(ODYSSEY_SYSCNT_FREQ / 1000000)

/* Boot Type */
#define ODY_BOOT_UNSUPPORTED	1
#define ODY_BOOT_SPI		2
#define ODY_BOOT_I3C		3
#define ODY_BOOT_REMOTE		7

#define ODYSSEY_IRQ_SEC_PHY_TIMER	29

/* BAR */
#define UAAX_PF_BAR0(x)		ODY_UAA_BAR_E_UAAX_PF_BAR0(x)
#define ECAM_PF_BAR2(x)		ODY_ECAM_BAR_E_ECAMX_PF_BAR2(x)

#define GIC_RDIST_OFFSET	0x80000ll
#define ODY_GICR_BASE		(ODY_GIC_BAR_E_GIC_PF_BAR0 + GIC_RDIST_OFFSET)

/* MRML definitions */
#define is_devmem_rsl(bar0)		(((bar0 >> 36ULL) & 0xFFF) == 0x87EULL)
#define is_devmem_ncb(bar2)		(((bar2 >> 36ULL) & 0xF00) == 0x800ULL)
#define MRML_RSL_INDEX(bar0)		((bar0 >> 24) & 0x3FF)
#define MRML_NCB_INDEX(bar2)		((bar2 >> 36) & 0xFF)

#define ARM_BL31_PLAT_PARAM_VAL		0x0f1e2d3c4b5a6978ULL

#define CPC_ARBID	0
#define CST_ARBID	1
#define GIC_ARBID	3
#define MIO_ARBID	5

#define CPC_NCB		0
#define CST_NCB		0
#define GIC_NCB		0
#define MIO_NCB		0

#define DSS_COUNT 10
#define DMC_COUNT (DSS_COUNT * 2)
#define DMC_TO_DSS(dmc_num) ((dmc_num) >> 1)

#endif
