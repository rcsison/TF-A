/*
 * Copyright (c) 2017-2025, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <common/debug.h>
#include <cdefs.h>
#include <drivers/arm/smmu_v3.h>
#include <drivers/delay_timer.h>
#include <lib/mmio.h>
#include <arch_features.h>

/* SMMU poll number of retries */
#define SMMU_POLL_TIMEOUT_US	U(1000)

/* SMMU command queue virtual address */
smmuv3_cmd_data_t *smmuv3_cmd_queue;

static int smmuv3_poll(uintptr_t smmu_reg, uint32_t mask,
				uint32_t value)
{
	uint32_t reg_val;
	uint64_t timeout;

	/* Set 1ms timeout value */
	timeout = timeout_init_us(SMMU_POLL_TIMEOUT_US);
	do {
		reg_val = mmio_read_32(smmu_reg);
		if ((reg_val & mask) == value)
			return 0;
	} while (!timeout_elapsed(timeout));

	ERROR("Timeout polling SMMUv3 register @%p\n", (void *)smmu_reg);
	ERROR("Read value 0x%x, expected 0x%x\n", reg_val,
		value == 0U ? reg_val & ~mask : reg_val | mask);
	return -1;
}

static uint32_t smmuv3_get_prod_cons(uintptr_t smmu_base, uintptr_t reg_offset)
{
	return mmio_read_32(smmu_base + reg_offset);
}

static uint32_t smmuv3_get_prod_cons_idx(uintptr_t smmu_base, uintptr_t reg_offset)
{
	return smmuv3_get_prod_cons(smmu_base, reg_offset) & SMMU_CMDQ_IDX_MASK;
}

static uint32_t smmuv3_get_prod_cons_wrap(uintptr_t smmu_base, uintptr_t reg_offset)
{
	return mmio_read_32(smmu_base + reg_offset) & SMMU_CMDQ_WRAP_BIT;
}

static void smmuv3_update_producer_idx(uintptr_t smmu_base, int idx)
{
	mmio_write_32(smmu_base + SMMU_CMDQ_PROD, (idx + 1) & SMMU_CMDQ_IDX_MASK);

	if (idx == SMMU_CMDQ_ENTRY_NUM - 1) {
		/* toggle the wrap bit */
		mmio_togglebits_32(smmu_base + SMMU_CMDQ_PROD, SMMU_CMDQ_WRAP_BIT);
	}
}

static int smmuv3_submit_command(uintptr_t smmu_base, smmuv3_cmd_data_t *cmd)
{
	/* check if the command queue is full */
	if ((smmuv3_get_prod_cons_idx(smmu_base, SMMU_CMDQ_PROD)
			== smmuv3_get_prod_cons_idx(smmu_base, SMMU_CMDQ_CONS)) &&
		(smmuv3_get_prod_cons_wrap(smmu_base, SMMU_CMDQ_PROD)
			!= smmuv3_get_prod_cons_wrap(smmu_base, SMMU_CMDQ_CONS))) {
		ERROR("SMMUv3 command queue is full.\n");
		return -1;
	}

	uint32_t prod_idx = smmuv3_get_prod_cons_idx(smmu_base, SMMU_CMDQ_PROD);

	/* Write the command to the command queue */
	mmio_write_64((uintptr_t)&(smmuv3_cmd_queue[prod_idx].lower), cmd->lower);
	mmio_write_64((uintptr_t)&(smmuv3_cmd_queue[prod_idx].upper), cmd->upper);

	smmuv3_update_producer_idx(smmu_base, prod_idx);

	if (smmuv3_poll(smmu_base + SMMU_GERROR, SMMU_GERROR_CMDQ_ERR, 0x0) != 0) {
		ERROR("SMMUv3 command queue error.\n");
		return -1;
	}

	if (smmuv3_poll(smmu_base + SMMU_CMDQ_CONS, GENMASK_32(31U, 0U),
		smmuv3_get_prod_cons(smmu_base, SMMU_CMDQ_PROD)) != 0) {
		ERROR("Failed to consume command in SMMUv3.\n");
		return -1;
	}

	return 0;
}

int smmuv3_cmd_queue_init(uintptr_t smmu_base, uintptr_t cmdq_pa, uintptr_t cmdq_va)
{
	smmuv3_cmd_queue = (smmuv3_cmd_data_t *)cmdq_va;

	/* Initialize the SMMU command queue */
	for (unsigned int i = 0; i < SMMU_CMDQ_ENTRY_NUM; i++) {
		smmuv3_cmd_queue[i].upper = 0;
		smmuv3_cmd_queue[i].lower = 0;
	}

	flush_dcache_range((uintptr_t)smmuv3_cmd_queue, sizeof(smmuv3_cmd_queue));

	/* Disable the command queue */
	mmio_clrsetbits_32(smmu_base + SMMU_CR0, SMMU_CR0_CMDQEN, 0);

	/* Configure the SMMU command queue */
	uint64_t cmdq_config_val = 0U;
	cmdq_config_val |= (uintptr_t)cmdq_pa & SMMU_CMDQ_ADDR_MASK;
	cmdq_config_val |= (SMMU_CMDQ_LOG2SIZE & 0x1F);
	mmio_write_64(smmu_base + SMMU_CMDQ_BASE, cmdq_config_val);

	mmio_write_32(smmu_base + SMMU_IDR1, (SMMU_CMDQ_LOG2SIZE << 21U) & SMMU_IDR1_CMDQS_MASK);
	mmio_write_32(smmu_base + SMMU_CMDQ_PROD, 0U);
	mmio_write_32(smmu_base + SMMU_CMDQ_CONS, 0U);

	/* Enable the SMMU command queue */
	mmio_setbits_32(smmu_base + SMMU_CR0, SMMU_CR0_CMDQEN);
	if (smmuv3_poll(smmu_base + SMMU_CR0ACK,
			SMMU_CR0_CMDQEN, SMMU_CR0_CMDQEN) != 0) {
		return -1;
	}

	return 0;
}

int smmuv3_cmd_queue_destroy(uintptr_t smmu_base)
{
	/* Disable the command queue */
	mmio_clrsetbits_32(smmu_base + SMMU_CR0, SMMU_CR0_CMDQEN, 0);

	/* Wait for command queue to be disabled */
	if (smmuv3_poll(smmu_base + SMMU_CR0ACK,
			SMMU_CR0_CMDQEN, 0) != 0) {
		return -1;
	}

	return 0;
}


/*
 * Abort all incoming transactions in order to implement a default
 * deny policy on reset.
 */
int __init smmuv3_security_init(uintptr_t smmu_base)
{
	/* Attribute update has completed when SMMU_(S)_GBPA.Update bit is 0 */
	if (smmuv3_poll(smmu_base + SMMU_GBPA, SMMU_GBPA_UPDATE, 0U) != 0U)
		return -1;

	/*
	 * SMMU_(S)_CR0 resets to zero with all streams bypassing the SMMU,
	 * so just abort all incoming transactions.
	 */
	mmio_setbits_32(smmu_base + SMMU_GBPA,
			SMMU_GBPA_UPDATE | SMMU_GBPA_ABORT);

	if (smmuv3_poll(smmu_base + SMMU_GBPA, SMMU_GBPA_UPDATE, 0U) != 0U)
		return -1;

	/* Check if the SMMU supports secure state */
	if ((mmio_read_32(smmu_base + SMMU_S_IDR1) &
				SMMU_S_IDR1_SECURE_IMPL) == 0U)
		return 0;

	/* Abort all incoming secure transactions */
	if (smmuv3_poll(smmu_base + SMMU_S_GBPA, SMMU_S_GBPA_UPDATE, 0U) != 0U)
		return -1;

	mmio_setbits_32(smmu_base + SMMU_S_GBPA,
			SMMU_S_GBPA_UPDATE | SMMU_S_GBPA_ABORT);

	return smmuv3_poll(smmu_base + SMMU_S_GBPA, SMMU_S_GBPA_UPDATE, 0U);
}

/* Initialize the SMMU by invalidating all secure caches and TLBs. */
int __init smmuv3_init(uintptr_t smmu_base)
{
	/*
	 * Initiate invalidation of secure caches and TLBs if the SMMU
	 * supports secure state. If not, it's implementation defined
	 * as to how SMMU_S_INIT register is accessed.
	 * As per Arm SMMUv3 specification the SMMU_S_INIT register in a SMMU
	 * with RME implementation has following properties:
	 * a) all SMMU registers that are specified to be accessible only in
	 *    the Secure physical address space are additionally accessible in
	 *    Root physical address space.
	 * b) as GPT information is permitted to be cached in a TLB, the
	 *    SMMU_S_INIT.INV_ALL operation also invalidates all GPT information
	 *    cached in TLBs.
	 * Additionally, it is Root firmware’s responsibility to write to
	 * INV_ALL before enabling SMMU_ROOT_CR0.{ACCESSEN,GPCEN}.
	 */
	mmio_write_32(smmu_base + SMMU_S_INIT, SMMU_S_INIT_INV_ALL);

	/* Wait for global invalidation operation to finish */
	if (smmuv3_poll(smmu_base + SMMU_S_INIT,
			SMMU_S_INIT_INV_ALL, 0U) != 0) {
		return -1;
	}

#if ENABLE_RME

	if (is_feat_rme_present()) {
		if ((mmio_read_32(smmu_base + SMMU_ROOT_IDR0) &
				  SMMU_ROOT_IDR0_ROOT_IMPL) == 0U) {
			WARN("Skip SMMU GPC configuration.\n");
		} else {
			uint64_t gpccr_el3 = read_gpccr_el3();
			uint64_t gptbr_el3 = read_gptbr_el3();

			/* SMMU_ROOT_GPT_BASE_CFG[16] is RES0. */
			gpccr_el3 &= ~(1UL << 16);

			/*
			 * TODO: SMMU_ROOT_GPT_BASE_CFG is 64b in the spec,
			 * but SMMU model only accepts 32b access.
			 */
			mmio_write_32(smmu_base + SMMU_ROOT_GPT_BASE_CFG,
				      gpccr_el3);

			/*
			 * pa_gpt_table_base[51:12] maps to GPTBR_EL3[39:0]
			 * whereas it maps to SMMU_ROOT_GPT_BASE[51:12]
			 * hence needs a 12 bit left shit.
			 */
			mmio_write_64(smmu_base + SMMU_ROOT_GPT_BASE,
				      gptbr_el3 << 12);

			/*
			 * GPCEN=1: All clients and SMMU-originated accesses,
			 *          except GPT-walks, are subject to GPC.
			 *
			 * It is recommended to set GPCEN and wait for completion
			 * prior to setting ACCESSEN.
			 */
			mmio_setbits_32(smmu_base + SMMU_ROOT_CR0,
					SMMU_ROOT_CR0_GPCEN);

			/* Poll for GPCEN ack bit. */
			if (smmuv3_poll(smmu_base + SMMU_ROOT_CR0ACK,
					SMMU_ROOT_CR0_GPCEN,
					SMMU_ROOT_CR0_GPCEN) != 0) {
				WARN("Failed enabling SMMU GPC.\n");
			}

			/*
			 * ACCESSEN=1: SMMU- and client-originated accesses are
			 *             not terminated by this mechanism.
			 */
			mmio_setbits_32(smmu_base + SMMU_ROOT_CR0,
					SMMU_ROOT_CR0_GPCEN |
					SMMU_ROOT_CR0_ACCESSEN);

			/* Poll for ACCESSEN ack bit. */
			if (smmuv3_poll(smmu_base + SMMU_ROOT_CR0ACK,
					SMMU_ROOT_CR0_ACCESSEN,
					SMMU_ROOT_CR0_ACCESSEN) != 0) {
				WARN("Failed enabling SMMU ACCESS.\n");

				/*
				 * Do not return in error, but fall back to
				 * invalidating all entries through the secure
				 * register file.
				 */
			}
		}
	}

#endif /* ENABLE_RME */

	return 0;
}

int smmuv3_ns_set_abort_all(uintptr_t smmu_base)
{
	/* Attribute update has completed when SMMU_GBPA.Update bit is 0 */
	if (smmuv3_poll(smmu_base + SMMU_GBPA, SMMU_GBPA_UPDATE, 0U) != 0U) {
		return -1;
	}

	/*
	 * Set GBPA's ABORT bit. Other GBPA fields are presumably ignored then,
	 * so simply preserve their value.
	 */
	mmio_setbits_32(smmu_base + SMMU_GBPA, SMMU_GBPA_UPDATE | SMMU_GBPA_ABORT);
	if (smmuv3_poll(smmu_base + SMMU_GBPA, SMMU_GBPA_UPDATE, 0U) != 0U) {
		return -1;
	}

	/* Disable the SMMU to engage the GBPA fields previously configured. */
	mmio_clrbits_32(smmu_base + SMMU_CR0, SMMU_CR0_SMMUEN);
	if (smmuv3_poll(smmu_base + SMMU_CR0ACK, SMMU_CR0_SMMUEN, 0U) != 0U) {
		return -1;
	}

	return 0;
}

int smmuv3_invalidate_L1_L2(uintptr_t smmu_base, uintptr_t cmdq_pa, uintptr_t cmdq_va)
{
	int rc = smmuv3_cmd_queue_init(smmu_base, cmdq_pa, cmdq_va);
	if (rc != 0) {
		ERROR("SMMU failed to initialize command queue\n");
		smmuv3_cmd_queue_destroy(smmu_base);
		return rc;
	}

	smmuv3_cmd_data_t invalidate_cmd = {
		.lower = CMD_TLBI_NSNH_ALL,
		.upper = 0U
	};

	rc = smmuv3_submit_command(smmu_base, &invalidate_cmd);
	if (rc != 0) {
		ERROR("SMMU failed to submit command\n");
		smmuv3_cmd_queue_destroy(smmu_base);
		return rc;
	}

	rc = smmuv3_cmd_queue_destroy(smmu_base);
	if (rc != 0) {
		ERROR("SMMU failed to disable command queue\n");
		return rc;
	}

	return 0;
}
