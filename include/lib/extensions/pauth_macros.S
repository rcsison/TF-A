/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef PAUTH_MACROS_S
#define PAUTH_MACROS_S

#include <arch.h>
#include <common/asm_macros_common.S>
#include <lib/el3_runtime/cpu_data.h>

	/*
	 * Initialise PAuth registers and enable it at ELx. Must be called after
	 * MMU on, since it depends on TCR_ELx.TySZ
	 * Clobbers: x0 to x2
	 */
	.macro pauth_init_enable_el3
#if ENABLE_PAUTH
#if ENABLE_PAUTH == 2
	/* skip if not present in hardware */
	is_feat_pauth_present_asm x0, x1
	beq 1f
#endif

	bl	plat_init_apkey

	/* Program instruction key A used by the Trusted Firmware */
	msr	APIAKeyLo_EL1, x0
	msr	APIAKeyHi_EL1, x1

#if IMAGE_BL31
	/* tpidr_el3 contains the address of the cpu_data structure */
	mrs	x2, tpidr_el3
	/* Store apiakey in cpu_data */
	stp	x0, x1, [x2, #CPU_DATA_APIAKEY_OFFSET]!
#endif /* IMAGE_BL31 */
#if IMAGE_BL1
	/* BL1 does not use cpu_data and has dedicated storage */
	adr_l	x2, bl1_apiakey
	stp	x0, x1, [x2]
#endif /* IMAGE_BL1 */

	/* Enable pointer authentication */
	mrs	x0, sctlr_el3
	orr	x0, x0, #SCTLR_EnIA_BIT
	msr	sctlr_el3, x0
	isb
1:
#endif
	.endm

	/*
	 * In the BL31 warmboot entrypoint, we may have written the cpu_data
	 * before data caching was turned on. Flush the caches so nothing stale
	 * is read.
	 */
	.macro pauth_inv_cpu_data
#if !(HW_ASSISTED_COHERENCY || WARMBOOT_ENABLE_DCACHE_EARLY) && ENABLE_PAUTH
	/* tpidr_el3 contains the address of the cpu_data structure */
	mrs	x0, tpidr_el3
	add	x0, x0, #CPU_DATA_APIAKEY_OFFSET
	mov	x1, #CPU_DATA_APIAKEY_SIZE
	bl	inv_dcache_range
#endif
	.endm

	.macro pauth_init_enable_el1
#if ENABLE_PAUTH
#if ENABLE_PAUTH == 2
	/* skip if not present in hardware */
	is_feat_pauth_present_asm x0, x1
	beq 1f
#endif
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
