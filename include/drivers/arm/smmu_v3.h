/*
 * Copyright (c) 2017-2025, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef SMMU_V3_H
#define SMMU_V3_H

#include <stdint.h>
#include <lib/utils_def.h>
#include <platform_def.h>

/* SMMUv3 register offsets from device base */
#define SMMU_IDR1	U(0x0004)
#define SMMU_CR0	U(0x0020)
#define SMMU_CR0ACK	U(0x0024)
#define SMMU_GBPA	U(0x0044)
#define SMMU_GERROR	U(0x0060)
#define SMMU_CMDQ_BASE U(0x0090)
#define SMMU_CMDQ_PROD U(0x0098)
#define SMMU_CMDQ_CONS U(0x009c)
#define SMMU_S_IDR1	U(0x8004)
#define SMMU_S_INIT	U(0x803c)
#define SMMU_S_GBPA	U(0x8044)

/*
 * TODO: SMMU_ROOT_PAGE_OFFSET is platform specific.
 * Currently defined as a command line model parameter.
 */
#if ENABLE_RME

#define SMMU_ROOT_PAGE_OFFSET	(PLAT_ARM_SMMUV3_ROOT_REG_OFFSET)
#define SMMU_ROOT_IDR0		U(SMMU_ROOT_PAGE_OFFSET + 0x0000)
#define SMMU_ROOT_IIDR		U(SMMU_ROOT_PAGE_OFFSET + 0x0008)
#define SMMU_ROOT_CR0		U(SMMU_ROOT_PAGE_OFFSET + 0x0020)
#define SMMU_ROOT_CR0ACK	U(SMMU_ROOT_PAGE_OFFSET + 0x0024)
#define SMMU_ROOT_GPT_BASE	U(SMMU_ROOT_PAGE_OFFSET + 0x0028)
#define SMMU_ROOT_GPT_BASE_CFG	U(SMMU_ROOT_PAGE_OFFSET + 0x0030)
#define SMMU_ROOT_GPF_FAR	U(SMMU_ROOT_PAGE_OFFSET + 0x0038)
#define SMMU_ROOT_GPT_CFG_FAR	U(SMMU_ROOT_PAGE_OFFSET + 0x0040)
#define SMMU_ROOT_TLBI		U(SMMU_ROOT_PAGE_OFFSET + 0x0050)
#define SMMU_ROOT_TLBI_CTRL	U(SMMU_ROOT_PAGE_OFFSET + 0x0058)

#endif /* ENABLE_RME */

/* SMMU command queue configuration*/
#define SMMU_CMDQ_LOG2SIZE      4
#define SMMU_CMDQ_ENTRY_NUM     (1UL << SMMU_CMDQ_LOG2SIZE)
#define SMMU_CMDQ_SIZE          (SMMU_CMDQ_ENTRY_NUM * 16UL)
#define SMMU_CMDQ_ADDR_MASK     GENMASK_64(51U, 5U)
#define SMMU_CMDQ_IDX_MASK      GENMASK_32(SMMU_CMDQ_LOG2SIZE - 1U, 0U)
#define SMMU_IDR1_CMDQS_MASK    GENMASK_32(25U, 21U)
#define SMMU_CMDQ_WRAP_BIT      (1UL << SMMU_CMDQ_LOG2SIZE)

/* SMMU_CR0 and SMMU_CR0ACK register fields */
#define SMMU_CR0_SMMUEN			(1UL << 0)
#define SMMU_CR0_CMDQEN		    (1UL << 3)

/* SMMU_GBPA register fields */
#define SMMU_GBPA_UPDATE		(1UL << 31)
#define SMMU_GBPA_ABORT			(1UL << 20)

/* SMMU_S_IDR1 register fields */
#define SMMU_S_IDR1_SECURE_IMPL		(1UL << 31)

/* SMMU_S_INIT register fields */
#define SMMU_S_INIT_INV_ALL		(1UL << 0)

/* SMMU_S_GBPA register fields */
#define SMMU_S_GBPA_UPDATE		(1UL << 31)
#define SMMU_S_GBPA_ABORT		(1UL << 20)

/* SMMU_ROOT_IDR0 register fields */
#define SMMU_ROOT_IDR0_ROOT_IMPL	(1UL << 0)
#define SMMU_ROOT_IDR0_BA_REALM_SHIFT	22U
#define SMMU_ROOT_IDR0_BA_REALM_MASK	GENMASK_32(31U, SMMU_ROOT_IDR0_BA_REALM_SHIFT)

/* SMMU_ROOT_CR0 register fields */
#define SMMU_ROOT_CR0_GPCEN		(1UL << 1)
#define SMMU_ROOT_CR0_ACCESSEN		(1UL << 0)

/* SMMU_GERROR register fields*/
#define SMMU_GERROR_CMDQ_ERR		(1UL << 0)

/* SMMU CMD */
#define CMD_COMDQ_BASE_ADDR  ARM_DEVICE_BUFFER_BASE
#define CMD_TLBI_NSNH_ALL   0x30
typedef struct {
    uint64_t lower;
    uint64_t upper;
} smmuv3_cmd_data_t;

int smmuv3_init(uintptr_t smmu_base);
int smmuv3_security_init(uintptr_t smmu_base);

int smmuv3_ns_set_abort_all(uintptr_t smmu_base);

int smmuv3_cmd_queue_init(uintptr_t smmu_base, uintptr_t cmdq_va);
int smmuv3_invalidate_L1_L2(uintptr_t smmu_base, uintptr_t cmdq_va);
int smmuv3_cmd_queue_destroy(uintptr_t smmu_base);

#endif /* SMMU_V3_H */
