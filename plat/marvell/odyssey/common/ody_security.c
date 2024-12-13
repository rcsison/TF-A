/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <stdio.h>
#include <debug.h>
#include <arch.h>
#include <platform_def.h>
#include <plat_board_cfg.h>
#include <plat_ody_config.h>

#include <ody-arch.h>
#include <ody-csr.h>
#include "ody-csrs-sam.h"
#include "ody-csrs-tad_cmn.h"
#include "ody-csrs-tad.h"
#include "ody-csrs-dss.h"

#define MAX_ASC_REGIONS 4

#define CCS_ATTR_SEC_BIT_POS		0
#define CCS_ATTR_MAND_BIT_POS		1
#define CCS_ATTR_FIXD_BIT_POS		2
#define CCS_ATTR_PRESERVE_BIT_POS	3

#define CCS_ATTR_SEC_BIT_MASK		(1 << CCS_ATTR_SEC_BIT_POS)
#define CCS_ATTR_MAND_BIT_MASK		(1 << CCS_ATTR_MAND_BIT_POS)
#define CCS_ATTR_FIXD_BIT_MASK		(1 << CCS_ATTR_FIXD_BIT_POS)
#define CCS_ATTR_PRESERVE_BIT_MASK	(1 << CCS_ATTR_PRESERVE_BIT_POS)

#define ASC_DEF_SIZE_MASK		((1 << 24) - 1)

typedef enum {
	TAD_FLUSH_TYPE_CLEAN_INVAL = 0,
	TAD_FLUSH_TYPE_MAKE_INVAL,
	TAD_FLUSH_TYPE_CLEAN_SHARED
} tad_cmn_flush_type_t;

typedef struct ccs_region {
	ccs_region_index_t number;
	uint8_t asc_index;
	uint8_t free;
	uint16_t attr;
	uint64_t start;
	uint64_t end;
	uint64_t first_free;
} ccs_region_t;

struct ccs_region ccs_map[MAX_ASC_REGIONS] = {
	/* Secure-Non preserve memory used by ATF */
	[SEC_REGION_0] = {
		.free = 0,
		.attr = CCS_ATTR_SEC_BIT_MASK | CCS_ATTR_MAND_BIT_MASK | CCS_ATTR_FIXD_BIT_MASK,
		},
	/* Non-Secure-Non preserve memory for uboot and linux */
	[NSEC_REGION_0] = {
		.free = 0,
		.attr = CCS_ATTR_MAND_BIT_MASK,
		},
	/* Non-Secure-Non preserve memory for LMT lines */
	[NSEC_LMT_REGION] = {
		.free = 1,
		.attr = 0,
		},
	/* Non secure preserve memory, not used */
	[NSEC_PRESERVE_REGION_0] = {
		.free = 1,
		.attr = 0,
		},
#ifdef USER_PRESEVE_REGION
	/* User defined non secure preserve memory */
	[USER_PRESERVE_REGION_0] = {
		.free = 1,
		.attr = 0,
		},
	/* Secure preserve memory, not used. Reserving the id for now */
	[SEC_PRESERVE_REGION_0] = {
		.free = 1,
		.attr = CCS_ATTR_SEC_BIT_MASK,
		},
#endif
};

/*
 * Create a new ASC region map using a given memory range in one of the ASC regions
 */
static int create_new_asc_region(uint64_t start, uint64_t size, uint64_t attr,
				 int *region_index)
{
	ody_sam_asc_regionx_attr_t asc_attr;
	int index;
	ccs_region_t *region;

	if (*region_index < 0) {
		/* If the region index is not predefined, find the first available */
		for (index = CCS_REGION_IDX_MAX; index < MAX_ASC_REGIONS; index++) {
			/* Find not enabled ASC region specifier */
			asc_attr.u = CSR_READ(ODY_SAM_ASC_REGIONX_ATTR(index));
			if (asc_attr.s.s_en || asc_attr.s.ns_en)
				continue;
			else
				break;
		}
	} else {
		index = *region_index;
		if (index >= MAX_ASC_REGIONS)
			return -1;

		asc_attr.u = CSR_READ(ODY_SAM_ASC_REGIONX_ATTR(index));
		if (asc_attr.s.s_en || asc_attr.s.ns_en)
			return -1;
	}

	if (index < MAX_ASC_REGIONS) {
		CSR_WRITE(ODY_SAM_ASC_REGIONX_START(index), start);
		CSR_WRITE(ODY_SAM_ASC_REGIONX_END(index), start + size - 1);

		asc_attr.u = attr;
		CSR_WRITE(ODY_SAM_ASC_REGIONX_ATTR(index), asc_attr.u);

		/* Store ASC region index for later use */
		*region_index = index;

		region = &ccs_map[index];
		if (asc_attr.s.s_en)
			region->attr |= CCS_ATTR_SEC_BIT_MASK;
		region->start = CSR_READ(ODY_SAM_ASC_REGIONX_START(index));
		region->end = CSR_READ(ODY_SAM_ASC_REGIONX_END(index)) | ASC_DEF_SIZE_MASK;
		region->first_free = region->start;
		region->free = 0;

		return 0;
	}
	return -1;
}

static uint64_t sam_region_get_info(ccs_region_index_t index, uint64_t *start)
{
	ody_sam_asc_regionx_attr_t asc_attr;
	uint64_t reg_start, reg_end;

	if (index >= CCS_REGION_IDX_MAX)
		return 0;

	reg_start = CSR_READ(ODY_SAM_ASC_REGIONX_START(index));
	reg_end = CSR_READ(ODY_SAM_ASC_REGIONX_END(index));
	asc_attr.u = CSR_READ(ODY_SAM_ASC_REGIONX_ATTR(index));

	/* Verify if user hasnt configured yet or misconfigured */
	if ((!asc_attr.s.s_en && !asc_attr.s.ns_en) ||
		reg_end < reg_start) {
		return 0;
	}

	/* REGIONX_END always reports lower 24 bits as 0 */
	reg_end |= ASC_DEF_SIZE_MASK;

	/* Return start and size */
	*start = reg_start;
	return reg_end - reg_start + 1;
}

/*
 * Adjust the given asc region by reducing it's size by requested size
 * Also create new asc region of requested memory size. Request memory
 * size must be 16M aligned.
 * Return zero on success and -ve on failure
 */
int adjust_asc_region(ccs_region_index_t index, uint64_t size, int *new_index)
{
	ody_sam_asc_regionx_attr_t asc_attr, attr;
	uint64_t reg_start, reg_end;

	/* Size must be in multiple of 16M */
	if (size & ASC_DEF_SIZE_MASK) {
		ERROR("%s: SAM: Requested size (%lx) not 16M aligned\n",
		      __func__, size);
		return -1;
	}

	reg_start = CSR_READ(ODY_SAM_ASC_REGIONX_START(index));
	reg_end = CSR_READ(ODY_SAM_ASC_REGIONX_END(index));

	/* REGIONX_END always reports lower 24 bits as 0 */
	reg_end |= ASC_DEF_SIZE_MASK;

	if (size > (reg_end - reg_start + 1)) {
		ERROR("%s: %d Err size = %lx, Requested Size = %lx\n",
			__func__, index, (reg_end - reg_start + 1), size);
		return -1;
	}

	reg_end -= size;

	/* Disable, Re-size and re-enable original ASC region */
	attr.u = asc_attr.u = CSR_READ(ODY_SAM_ASC_REGIONX_ATTR(index));
	attr.s.s_en = 0;
	attr.s.ns_en = 0;
	CSR_WRITE(ODY_SAM_ASC_REGIONX_ATTR(index), attr.u);
	CSR_WRITE(ODY_SAM_ASC_REGIONX_END(index), reg_end);
	CSR_WRITE(ODY_SAM_ASC_REGIONX_ATTR(index), asc_attr.u);

	/* Create ASC region of reduced memory with same attribute */
	if (create_new_asc_region(reg_end + 1, size, asc_attr.u, new_index)) {
		ERROR("%s: SAM: Cannot map new region in ASC\n", __func__);
		return -1;
	}

	return 0;
}

/*
 * Simply mark previously allocated ASC region as secure or non-secure
 * based on the ATF region type as enumerated by ccs_region_index_t.
 * Does not impact the allocated region's start-end range.
 */
int adjust_asc_region_security(const int index)
{
	ccs_region_t *region = &ccs_map[index];

	ody_sam_asc_regionx_attr_t attr = { .u = CSR_READ(ODY_SAM_ASC_REGIONX_ATTR(index)) };

	/* Check index range and ensure region has been configured */
	if ((index >= CCS_REGION_IDX_MAX) ||
		(!attr.s.s_en && !attr.s.ns_en)) {
		VERBOSE("%s SAM: ASC region%d is invalid\n", __func__, index);
		return -1;
	}

	if (region->attr & CCS_ATTR_SEC_BIT_MASK) {
		attr.s.s_en = 1;
		attr.s.ns_en = 0;
	} else {
		attr.s.ns_en = 1;
		attr.s.s_en = 0;
	}
	CSR_WRITE(ODY_SAM_ASC_REGIONX_ATTR(index), attr.u);

	return 0;
}

/*
 * Returns start and size info of the ASC region
 */
uint64_t memory_region_get_info(int index, uint64_t *start)
{
	return sam_region_get_info(index, start);
}

/*
 * Flush the LLC Cache
 */
void llc_flush(void)
{
	int i, num_tads;
	uint64_t tad_mask = 0;
	ody_tad_cmn_cache_flush_t ccf;
	ody_tad_cmn_const_t tcc = { .u = CSR_READ(ODY_TAD_CMN_CONST) };
	ody_tadx_cache_flush_status_t tcfs;

	num_tads = tcc.s.num_tads;
	VERBOSE("LLC Num of Tads %d rows %d cols %d\n",
		tcc.s.num_tads, tcc.s.num_rows, tcc.s.num_cols);
	VERBOSE("LLC dtg Ways %d Sets %d ltg Ways %d Sets %d\n",
		tcc.s.dtgways, tcc.s.dtgsets, tcc.s.ltgways, tcc.s.ltgsets);

	tad_mask = (1UL << num_tads) - 1;

	/* Write back all dirty data to Point of Persistence */
	ccf.s.flush_type = TAD_FLUSH_TYPE_CLEAN_SHARED;
	ccf.s.start      = 1;

	VERBOSE("Flushing the LLC (0x%lx)\n", ccf.u);
	CSR_WRITE(ODY_TAD_CMN_CACHE_FLUSH, ccf.u);
	while (tad_mask) {
		for (i = 0; i < num_tads; i++) {
			if (tad_mask & (1UL << i)) {
				tcfs.u = CSR_READ(ODY_TADX_CACHE_FLUSH_STATUS(i));
				if (tcfs.s.done)
					tad_mask &= ~(1UL << i);
			}
		}
	}

	VERBOSE("LLC flush done.\n");
}

/*
 * Dump ASC region map
 */
void dump_ccs_region_config(void)
{
	int index;
	ccs_region_t *region;
	uint64_t start, end;

	for (index = 0; index < MAX_ASC_REGIONS; index++) {
		region = &ccs_map[index];
		if (!region->free) {
			VERBOSE("ASC region %d Free %d\n", index, region->free);
			VERBOSE("Start 0x%lx End 0x%lx First_Free 0x%lx\n",
				region->start, region->end, region->first_free);
			VERBOSE("Secure %d Fixed %d Mandatory %d\n",
				region->attr & CCS_ATTR_SEC_BIT_MASK,
				region->attr & CCS_ATTR_FIXD_BIT_MASK,
				region->attr & CCS_ATTR_MAND_BIT_MASK);

			start = region->start;
			end = region->end;

			switch (index) {
			case SECURE_NONPRESERVE:
				NOTICE("Sec Nonpreserve 0x%lx to 0x%lx (%ldMB)\n",
				start, end, ((end - start + 1) >> 20));
				break;
			case NSECURE_NONPRESERVE:
				NOTICE("NSec Nonpreserve 0x%lx to 0x%lx (%ldMB)\n",
				start, end, ((end - start + 1) >> 20));
				break;
			case NSEC_LMT_REGION:
				NOTICE("LMT Memory Region: 0x%lx to 0x%lx (%ldMB)\n",
				start, end, ((end - start + 1) >> 20));
				break;
			case NSEC_PRESERVE_REGION_0:
				NOTICE("NSec Preserve 0x%lx to 0x%lx (%ldMB)\n",
				start, end, ((end - start + 1) >> 20));
				break;
			case USER_PRESERVE_REGION_0:
				NOTICE("User NSec Preserved 0x%lx to 0x%lx (%ldMB)\n",
				start, end, ((end - start + 1) >> 20));
				break;
			}
		}
	}
}

/*
 * Function to read ASC region registers and initialize ccs region map
 */
void init_ccs_region_map(void)
{
	int index;
	ody_sam_asc_regionx_attr_t asc_attr;
	ccs_region_t *region;

	memset(ccs_map, 0, sizeof(ccs_map));
	for (index = 0; index < MAX_ASC_REGIONS; index++) {
		region = &ccs_map[index];
		region->number = region->asc_index = index;

		asc_attr.u = CSR_READ(ODY_SAM_ASC_REGIONX_ATTR(index));
		if (!asc_attr.s.s_en && !asc_attr.s.ns_en) {
			region->free = 1;
			continue;
		}

		if (asc_attr.s.s_en)
			region->attr |= CCS_ATTR_SEC_BIT_MASK;

		if ((index == NSEC_PRESERVE_REGION_0) ||
			(index == USER_PRESERVE_REGION_0) ||
			(index == SEC_PRESERVE_REGION_0))
			region->attr |= CCS_ATTR_PRESERVE_BIT_MASK;

		region->start = CSR_READ(ODY_SAM_ASC_REGIONX_START(index));
		region->end = CSR_READ(ODY_SAM_ASC_REGIONX_END(index)) | ASC_DEF_SIZE_MASK;
		region->first_free = region->start;
	}
}

/*
 * Initialize ASC region map and related data structures
 */
void ody_init_sam_asc(void)
{
#ifdef IMAGE_BL2
	/*
	 * It's expected that EBF has allocated second region.
	 * Now mark it as non-secure.
	 */
	adjust_asc_region_security(NSECURE_NONPRESERVE);
	adjust_asc_region_security(NSEC_PRESERVE_REGION_0);
#ifdef USER_PRESEVE_REGION
	adjust_asc_region_security(USER_PRESERVE_REGION_0);
#endif

	VERBOSE("Flushing L1C\n");
	dcsw_op_all(DCCISW);

	VERBOSE("Flushing LLC\n");
	llc_flush();

	VERBOSE("Flushing IC\n");
	__asm__ volatile("ic iallu\n"
			 "isb\n");
#endif

	/* Initialize ASC map from the register configuration */
	init_ccs_region_map();
}

/*
 * This function configures PCI EP streams' security in IOBN.
 *
 * On entry,
 *   secure: 0 to configure stream for NON-secure lookup
 *           1 to configure stream for SECURE lookup
 */
void ody_configure_pem_ep_security(int pem, int secure)
{
}

void ody_configure_dssreg_security(void)
{
	ody_dssx_rsl_ddrctl_permit_t ddrctl;
	ody_dssx_rsl_mct_permit_t mct;
	ody_dssx_mc_core_reset_n_t dssx_mc;
	int ch;

	if (ody_is_platform(PLATFORM_ASIM))
		return;

	for (ch = 0; ch < MAX_CHANNELS; ch++) {
		if (!(plat_ody_bcfg->bcfg.dmc_mask & (1 << ch)))
			continue;

		dssx_mc.u = CSR_READ(ODY_DSSX_MC_CORE_RESET_N(ch));
		if (!dssx_mc.s.s_mc_core_reset_n)
			continue;

		ddrctl.u = CSR_READ(ODY_DSSX_RSL_DDRCTL_PERMIT(ch));
		ddrctl.s.nsec_dis = 1;
		CSR_WRITE(ODY_DSSX_RSL_DDRCTL_PERMIT(ch), ddrctl.u);
		ddrctl.u = CSR_READ(ODY_DSSX_RSL_DDRCTL_PERMIT(ch));
		ddrctl.s.lock = 1;
		CSR_WRITE(ODY_DSSX_RSL_DDRCTL_PERMIT(ch), ddrctl.u);

		mct.u = CSR_READ(ODY_DSSX_RSL_MCT_PERMIT(ch));
		mct.s.nsec_dis = 1;
		CSR_WRITE(ODY_DSSX_RSL_MCT_PERMIT(ch), mct.u);
		mct.u = CSR_READ(ODY_DSSX_RSL_MCT_PERMIT(ch));
		mct.s.lock = 1;
		CSR_WRITE(ODY_DSSX_RSL_MCT_PERMIT(ch), mct.u);
	}
}
