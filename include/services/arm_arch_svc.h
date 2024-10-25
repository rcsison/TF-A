/*
 * Copyright (c) 2018-2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef ARM_ARCH_SVC_H
#define ARM_ARCH_SVC_H

#define SMCCC_VERSION			U(0x80000000)
#define SMCCC_ARCH_FEATURES		U(0x80000001)
#define SMCCC_ARCH_SOC_ID		U(0x80000002)
#define SMCCC_ARCH_WORKAROUND_1		U(0x80008000)
#define SMCCC_ARCH_WORKAROUND_2		U(0x80007FFF)
#define SMCCC_ARCH_WORKAROUND_3		U(0x80003FFF)
#define SMCCC_ARCH_FEATURE_AVAILABILITY		U(0x80000003)

#define SMCCC_GET_SOC_VERSION		U(0)
#define SMCCC_GET_SOC_REVISION		U(1)

#ifndef __ASSEMBLER__
#include <lib/cassert.h>

/*
 * XYZ_EL3_FEATS - list all bits that are relevant for feature enablement. It's
 * a constant list, irrespective of what features are built or present in
 * hardware. This relies on the fact that if the feature is in any way disabled,
 * then the relevant bit will simply not be written.
 *
 * XYZ_EL3_IGNORED - list of all bits that are not relevant for feature
 * enablement and should not be reported to lower ELs
 *
 * XYZ_EL3_FLIPPED - bits with an active 0, rather than the usual active 1. The
 * spec uses 1 to mean that the feature will not trap, so these need to be
 * inverted.
 */
#define SCR_EL3_FEATS (								\
	SCR_FGTEN2_BIT		| /* FEAT_FGT2 */				\
	SCR_D128En_BIT		| /* FEAT_D128 */				\
	SCR_PIEN_BIT		| /* FEAT_S1PIE */				\
	SCR_SCTLR2En_BIT	| /* FEAT_SCTLR2 */				\
	SCR_TCR2EN_BIT		| /* FEAT_TCR2 */				\
	SCR_ENTP2_BIT		| /* FEAT_SME */				\
	SCR_TRNDR_BIT		| /* FEAT_RNG_TRAP */				\
	SCR_GCSEn_BIT		| /* FEAT_GCS */				\
	SCR_HXEn_BIT		| /* FEAT_HCX */				\
	SCR_AMVOFFEN_BIT	| /* FEAT_AMUv1p1 */				\
	SCR_ECVEN_BIT		| /* FEAT_ECV */				\
	SCR_FGTEN_BIT		| /* FEAT_FGT */				\
	SCR_ATA_BIT		| /* FEAT_MTE2 */				\
	SCR_EnSCXT_BIT		| /* FEAT_CSV2_2 */				\
	SCR_APK_BIT		| /* FEAT_PAuth */				\
	SCR_TERR_BIT)		  /* FEAT_RAS */
#define SCR_EL3_FLIPPED (							\
	SCR_TRNDR_BIT		|						\
	SCR_TERR_BIT)
#define SCR_EL3_IGNORED (							\
	SCR_API_BIT		|						\
	SCR_RW_BIT		|						\
	SCR_SIF_BIT		|						\
	SCR_HCE_BIT		|						\
	SCR_FIQ_BIT		|						\
	SCR_IRQ_BIT		|						\
	SCR_NS_BIT		|						\
	SCR_RES1_BITS)
CASSERT((SCR_EL3_FEATS & SCR_EL3_IGNORED) == 0, scr_feat_is_ignored);
CASSERT((SCR_EL3_FLIPPED & SCR_EL3_FEATS) == SCR_EL3_FLIPPED, scr_flipped_not_a_feat);

#define CPTR_EL3_FEATS (							\
	TCPAC_BIT		| /* sys_reg_trace */				\
	TAM_BIT			| /* FEAT_AMUv1 */				\
	TTA_BIT			| /* sys_reg_trace */				\
	ESM_BIT			| /* FEAT_SME */				\
	TFP_BIT			|						\
	CPTR_EZ_BIT)		  /* FEAT_SVE */
#define CPTR_EL3_FLIPPED (							\
	TCPAC_BIT		|						\
	TAM_BIT			|						\
	TTA_BIT			|						\
	TFP_BIT)
CASSERT((CPTR_EL3_FLIPPED & CPTR_EL3_FEATS) == CPTR_EL3_FLIPPED, cptr_flipped_not_a_feat);

/*
 * Some features enables are expressed with more than 1 bit in order to cater
 * for multi world enablement. In those cases (BRB, TRB, SPE) only the last bit
 * is used and reported. This (ab)uses the convenient fact that the last bit
 * always means "enabled for this world" when context switched correctly.
 * The per-world values have been adjusted such that this is always true.
 */
#define MDCR_EL3_FEATS (							\
	MDCR_SBRBE(1UL)		| /* FEAT_BRBE */				\
	MDCR_TDCC_BIT		| /* FEAT_FGT */				\
	MDCR_NSTB(1UL)		| /* FEAT_TRBE */				\
	MDCR_TTRF_BIT		| /* FEAT_TRF */				\
	MDCR_NSPB(1UL)		| /* FEAT_SPE */				\
	MDCR_TDOSA_BIT		| /* FEAT_DoubleLock */				\
	MDCR_TDA_BIT		|						\
	MDCR_TPM_BIT)		  /* FEAT_PMUv3 */
#define MDCR_EL3_IGNORED (							\
	MDCR_EBWE_BIT		|						\
	MDCR_EnPMSN_BIT		|						\
	MDCR_SBRBE(2UL)		|						\
	MDCR_MTPME_BIT		|						\
	MDCR_NSTBE_BIT		|						\
	MDCR_NSTB(2UL)		|						\
	MDCR_SDD_BIT		|						\
	MDCR_SPD32(3UL)		|						\
	MDCR_NSPB(2UL)		|						\
	MDCR_NSPBE_BIT)
#define MDCR_EL3_FLIPPED (							\
	MDCR_TDCC_BIT		|						\
	MDCR_TTRF_BIT		|						\
	MDCR_TDOSA_BIT		|						\
	MDCR_TDA_BIT		|						\
	MDCR_TPM_BIT)
CASSERT((MDCR_EL3_FEATS & MDCR_EL3_IGNORED) == 0, mdcr_feat_is_ignored);
CASSERT((MDCR_EL3_FLIPPED & MDCR_EL3_FEATS) == MDCR_EL3_FLIPPED, mdcr_flipped_not_a_feat);

#define MPAM3_EL3_FEATS		(MPAM3_EL3_TRAPLOWER_BIT)
#define MPAM3_EL3_FLIPPED	(MPAM3_EL3_TRAPLOWER_BIT)
CASSERT((MPAM3_EL3_FLIPPED & MPAM3_EL3_FEATS) == MPAM3_EL3_FLIPPED, mpam3_flipped_not_a_feat);

/* The hex representations of these registers' S3 encoding */
#define SCR_EL3_OPCODE  			U(0x1E1100)
#define CPTR_EL3_OPCODE 			U(0x1E1140)
#define MDCR_EL3_OPCODE 			U(0x1E1320)
#define MPAM3_EL3_OPCODE 			U(0x1EA500)

#endif /* __ASSEMBLER__ */
#endif /* ARM_ARCH_SVC_H */
