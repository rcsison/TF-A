/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * This file contains all the helper functions required to access and modify
 * EL1 context registers at S-EL1.
 * This file will be built as part of bl32 image only for debug builds and
 * when the build flag "VALIDATE_EL1_CTX" is set.
 */

#include <arch_features.h>
#include <arch_helpers.h>
#include <common/debug.h>

#define DUMMY_CTX_VALUE		0xffffffff
#define	DUMMY_CTX_TCR_VALUE	0xffff0000
#define	DUMMY_CTX_TRF_VALUE	0xf
#define	DUMMY_CTX_GCS_VALUE	0xffff0000

static void modify_el1_common_regs(void)
{
	/**
	 * NOTE: Few EL1 registers "SCTLR_EL1, SPSR_EL1, ELR_EL1" are
	 *       left out consciously as those are important registers for
	 *       execution in each world and overwriting them with dummy value
	 *       would cause unintended crash.
	 */
	write_tcr_el1(DUMMY_CTX_VALUE);
	write_cpacr_el1(DUMMY_CTX_VALUE);
	write_csselr_el1(DUMMY_CTX_VALUE);
	write_esr_el1(DUMMY_CTX_VALUE);
	write_ttbr0_el1(DUMMY_CTX_VALUE);
	write_ttbr1_el1(DUMMY_CTX_VALUE);
	write_mair_el1(DUMMY_CTX_VALUE);
	write_amair_el1(DUMMY_CTX_VALUE);
	write_actlr_el1(DUMMY_CTX_VALUE);
	write_tpidr_el1(DUMMY_CTX_VALUE);
	write_tpidr_el0(DUMMY_CTX_VALUE);
	write_tpidrro_el0(DUMMY_CTX_VALUE);
	write_par_el1(DUMMY_CTX_VALUE);
	write_far_el1(DUMMY_CTX_VALUE);
	write_afsr0_el1(DUMMY_CTX_VALUE);
	write_afsr1_el1(DUMMY_CTX_VALUE);
	write_contextidr_el1(DUMMY_CTX_VALUE);
	write_vbar_el1(DUMMY_CTX_VALUE);
	write_mdccint_el1(DUMMY_CTX_VALUE);
	write_mdscr_el1(DUMMY_CTX_VALUE);
}

static void modify_el1_mte2_regs(void)
{
	if (is_feat_mte2_supported()) {
		write_tfsre0_el1(DUMMY_CTX_VALUE);
		write_tfsr_el1(DUMMY_CTX_VALUE);
		write_rgsr_el1(DUMMY_CTX_VALUE);
		write_gcr_el1(DUMMY_CTX_VALUE);
	}
}

static void modify_el1_ras_regs(void)
{
	if (is_feat_ras_supported()) {
		write_disr_el1(DUMMY_CTX_VALUE);
	}
}

static void modify_el1_s1pie_regs(void)
{
	if (is_feat_s1pie_supported()) {
		write_pire0_el1(DUMMY_CTX_VALUE);
		write_pir_el1(DUMMY_CTX_VALUE);
	}
}

static void modify_el1_s1poe_regs(void)
{
	if (is_feat_s1poe_supported()) {
		write_por_el1(DUMMY_CTX_VALUE);
	}
}

static void modify_el1_s2poe_regs(void)
{
	if (is_feat_s2poe_supported()) {
		write_s2por_el1(DUMMY_CTX_VALUE);
	}
}

static void modify_el1_tcr2_regs(void)
{
	if (is_feat_tcr2_supported()) {
		write_tcr2_el1(DUMMY_CTX_TCR_VALUE);
	}
}

static void modify_el1_trf_regs(void)
{
	if (is_feat_trf_supported()) {
		write_trfcr_el1(DUMMY_CTX_TRF_VALUE);
	}
}

static void modify_el1_gcs_regs(void)
{
	if (is_feat_gcs_supported()) {
		write_gcscr_el1(DUMMY_CTX_GCS_VALUE);
		write_gcscre0_el1(DUMMY_CTX_GCS_VALUE);
		write_gcspr_el1(DUMMY_CTX_GCS_VALUE);
		write_gcspr_el0(DUMMY_CTX_GCS_VALUE);
	}
}

void modify_el1_ctx_regs(void)
{
	INFO("TSP at S-EL1 modifying EL1 Ctx Registers with dummy values:\n");
	modify_el1_common_regs();
	modify_el1_mte2_regs();
	modify_el1_ras_regs();
	modify_el1_s1pie_regs();
	modify_el1_s1poe_regs();
	modify_el1_s2poe_regs();
	modify_el1_tcr2_regs();
	modify_el1_trf_regs();
	modify_el1_gcs_regs();
}
