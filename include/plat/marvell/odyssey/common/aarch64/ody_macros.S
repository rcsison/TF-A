/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef ODY_MACROS_S
#define ODY_MACROS_S
#include <arch.h>
#include <drivers/arm/gic_common.h>
#include <drivers/arm/gicv3.h>
#include <platform_def.h>

.section .rodata.gic_reg_name, "aS"
gic_regs: .asciz "icc_ctlr", "icc_hppir0", "icc_hppir1", "icc_rpr_el1", "icc_ap0r0_el1", ""

gicd_pend_reg:
	.asciz "gicd_ispendr regs (Offsets 0x200-0x27C)\n"	\
		" Offset:\t\t\tvalue\n"

newline:
	.asciz "\n"

spacer:
	.asciz ":\t\t 0x"

prefix:
	.asciz "0x"

	/* ---------------------------------------------
	 * The below macro prints out relevant GIC
	 * registers whenever an unhandled exception is
	 * taken in BL31.
	 * Expects GICD base in x16
	 * Clobbers x0 - x12, sp
	 * ---------------------------------------------
	 */
	.macro ody_print_gic_regs
	mrs	x8, ICC_CTLR_EL3
	mrs	x9, ICC_HPPIR0_EL1
	mrs	x10, ICC_HPPIR1_EL1
	mrs	x11, ICC_RPR_EL1
	mrs	x12, ICC_AP0R0_El1
	adr	x6, gic_regs
	bl	str_in_crash_buf_print
	b	print_gic_common

print_gic_common:
	/* Print the GICD_ISPENDR regs */
	add	x7, x16, #GICD_ISPENDR
	adr	x4, gicd_pend_reg
	bl	asm_print_str

gicd_ispendr_loop:
	sub	x4, x7, x16
	cmp	x4, #0x280
	b.eq	exit_print_gic_regs

	/* Print "0x" */
	adr	x4, prefix
	bl	asm_print_str

	/* Print offset */
	sub	x4, x7, x16
	mov	x5, #12
	bl	asm_print_hex_bits

	adr	x4, spacer
	bl	asm_print_str

	ldr	w4, [x7], #4
	bl	asm_print_hex

	adr	x4, newline
	bl	asm_print_str
	b	gicd_ispendr_loop
exit_print_gic_regs:
	.endm
#endif /* ODY_MACROS_S */
