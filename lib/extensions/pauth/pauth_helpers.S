/*
 * Copyright (c) 2019-2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <asm_macros.S>
#include <lib/el3_runtime/cpu_data.h>

	.global	pauth_init_enable_el1
	.global	pauth_disable_el1
	.global	pauth_init_enable_el3
	.global	pauth_disable_el3
	.globl	pauth_load_bl31_apiakey
	.globl	pauth_load_bl1_apiakey_enable

/* -------------------------------------------------------------
 * Helper function to detect whether FEAT_PAUTH_LR is supported
 * Returns x0, 0 for not supported, and 1 for supported
 * Clobbers x0 and x1
 * -------------------------------------------------------------
 */
func is_feat_pauth_lr_present
	/* First check id_aa64isar1_el1.api == 0b0110 */
	mrs	x0, id_aa64isar1_el1
	and	x1, x0, #(ID_AA64ISAR1_API_MASK << ID_AA64ISAR1_API_SHIFT)
	cmp	x1, #(0b0110 << ID_AA64ISAR1_API_SHIFT)
	beq	pauth_lr_supported
	/* Next check id_aa64isar1_el1.apa == 0b0110 */
	and	x1, x0, #(ID_AA64ISAR1_APA_MASK << ID_AA64ISAR1_APA_SHIFT)
	cmp	x1, #(0b0110 << ID_AA64ISAR1_APA_SHIFT)
	beq	pauth_lr_supported
	/* Last, check id_aa64isar2_el1.apa3 == 0b0110 */
	mrs	x0, id_aa64isar2_el1
	and	x1, x0, #(ID_AA64ISAR2_APA3_MASK << ID_AA64ISAR2_APA3_SHIFT)
	cmp	x1, #(0b0110 << ID_AA64ISAR2_APA3_SHIFT)
	beq	pauth_lr_supported
	mov	x0, #0
	ret

pauth_lr_supported:
	mov	x0, #1
	ret
endfunc is_feat_pauth_lr_present

/* -------------------------------------------------------------
 * Program APIAKey_EL1 and enable pointer authentication in EL1
 * -------------------------------------------------------------
 */
func pauth_init_enable_el1
	stp	x29, x30, [sp, #-16]!

	/* Initialize platform key */
	bl	plat_init_apkey

	/* Program instruction key A used by the Trusted Firmware */
	msr	APIAKeyLo_EL1, x0
	msr	APIAKeyHi_EL1, x1

	/* Enable pointer authentication */
	mrs	x0, sctlr_el1
	orr	x0, x0, #SCTLR_EnIA_BIT

#if ENABLE_BTI
	 /* Enable PAC branch type compatibility */
	bic	x0, x0, #(SCTLR_BT0_BIT | SCTLR_BT1_BIT)
#endif
	msr	sctlr_el1, x0

#if ARM_ARCH_AT_LEAST(9, 4) && ENABLE_FEAT_SCTLR2
	/*
	 * Check if PAUTH_LR can be enabled, and if so enable for EL0/1.
	 * We don't have to check for SCTLR2 here because FEAT_PAUTH_LR which
	 * we do check for here will never be present without FEAT_SCTLR2, and
	 * the ENABLE_FEAT_SCTLR2 flag means this reg is enabled.
	 */
	bl	is_feat_pauth_lr_present
	cbz	x0, skip_pauth_lr_init_el1
	mrs	x0, sctlr2_el3
	orr	x0, x0, #(SCTLR2_EnPACM_BIT | SCTLR2_EnPACM0_BIT)
	msr	sctlr2_el3, x0
skip_pauth_lr_init_el1:
#endif

	isb

	ldp	x29, x30, [sp], #16
	ret
endfunc pauth_init_enable_el1

/* -------------------------------------------------------------
 * Disable pointer authentication in EL1
 * -------------------------------------------------------------
 */
func pauth_disable_el1
	mrs	x0, sctlr_el1
	bic	x0, x0, #SCTLR_EnIA_BIT
	msr	sctlr_el1, x0
	isb
	ret
endfunc pauth_disable_el1

/* -------------------------------------------------------------
 * Program APIAKey_EL1 and enable pointer authentication in EL3
 * -------------------------------------------------------------
 */
func pauth_init_enable_el3
	stp	x29, x30, [sp, #-16]!

	/* Initialize platform key */
	bl	plat_init_apkey

	/* Program instruction key A used by the Trusted Firmware */
	msr	APIAKeyLo_EL1, x0
	msr	APIAKeyHi_EL1, x1

	/* Enable pointer authentication */
	mrs	x0, sctlr_el3
	orr	x0, x0, #SCTLR_EnIA_BIT

#if ENABLE_BTI
	 /* Enable PAC branch type compatibility */
	bic	x0, x0, #SCTLR_BT_BIT
#endif
	msr	sctlr_el3, x0

#if ARM_ARCH_AT_LEAST(9, 4)
	/* Check if PAUTH_LR can be enabled, and if so enable for EL3 */
	bl	is_feat_pauth_lr_present
	cbz	x0, skip_pauth_lr_init_el3
	mrs	x0, sctlr2_el3
	orr	x0, x0, #SCTLR2_EnPACM_BIT
	msr	sctlr2_el3, x0
skip_pauth_lr_init_el3:
#endif

	isb

	ldp	x29, x30, [sp], #16
	ret
endfunc pauth_init_enable_el3

/* -------------------------------------------------------------
 * Disable pointer authentication in EL3
 * -------------------------------------------------------------
 */
func pauth_disable_el3
	mrs	x0, sctlr_el3
	bic	x0, x0, #SCTLR_EnIA_BIT
	msr	sctlr_el3, x0
	isb
	ret
endfunc pauth_disable_el3

/* -------------------------------------------------------------
 * The following functions strictly follow the AArch64 PCS
 * to use x9-x17 (temporary caller-saved registers) to load
 * the APIAKey_EL1 and enable pointer authentication.
 * -------------------------------------------------------------
 */
func pauth_load_bl31_apiakey
	/* tpidr_el3 contains the address of cpu_data structure */
	mrs	x9, tpidr_el3

	/* Load apiakey from cpu_data */
	ldp	x10, x11, [x9, #CPU_DATA_APIAKEY_OFFSET]

	/* Program instruction key A */
	msr	APIAKeyLo_EL1, x10
	msr	APIAKeyHi_EL1, x11
	isb
	ret
endfunc pauth_load_bl31_apiakey

func pauth_load_bl1_apiakey_enable
	/* Load instruction key A used by the Trusted Firmware */
	adrp	x9, bl1_apiakey
	add	x9, x9, :lo12:bl1_apiakey
	ldp	x10, x11, [x9]

	/* Program instruction key A */
	msr	APIAKeyLo_EL1, x10
	msr	APIAKeyHi_EL1, x11

	/* Enable pointer authentication */
	mrs	x9, sctlr_el3
	orr	x9, x9, #SCTLR_EnIA_BIT

#if ENABLE_BTI
	 /* Enable PAC branch type compatibility */
	bic	x9, x9, #SCTLR_BT_BIT
#endif
	msr	sctlr_el3, x9
	isb
	ret
endfunc pauth_load_bl1_apiakey_enable
