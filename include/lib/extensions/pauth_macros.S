/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef PAUTH_MACROS_S
#define PAUTH_MACROS_S

#include <arch.h>
#include <common/asm_macros_common.S>

	/*
	 * Initialise PAuth registers and enable it at ELx. Must be called after
	 * MMU on, since it depends on TCR_ELx.TySZ
	 * Clobbers: x0 to x2
	 */
	.macro pauth_init_enable_el3
#if ENABLE_PAUTH
	bl	plat_init_apkey

	/* Program instruction key A used by the Trusted Firmware */
	msr	APIAKeyLo_EL1, x0
	msr	APIAKeyHi_EL1, x1

	/* Enable pointer authentication */
	mrs	x0, sctlr_el3
	orr	x0, x0, #SCTLR_EnIA_BIT
	msr	sctlr_el3, x0
	isb
1:
#endif
	.endm

	.macro pauth_init_enable_el1
#if ENABLE_PAUTH
	bl	plat_init_apkey

	/* Program instruction key A used by the Trusted Firmware */
	msr	APIAKeyLo_EL1, x0
	msr	APIAKeyHi_EL1, x1

	/* Enable pointer authentication */
	mrs	x0, sctlr_el1
	orr	x0, x0, #SCTLR_EnIA_BIT
	msr	sctlr_el1, x0
	isb
1:
#endif
	.endm
#endif /* PAUTH_MACROS_S */
