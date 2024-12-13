/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef PLAT_MACROS_S
#define PLAT_MACROS_S

#include <ody_macros.S>

#define ODYSSEY_GICD_BASE	0x801000000000ll

/* -------------------------------------------------
 * The below macro prints out relevant GIC registers
 * -------------------------------------------------
 */
.macro plat_crash_print_regs
	mov_imm x16, ODYSSEY_GICD_BASE
	ody_print_gic_regs
.endm

#endif /* PLAT_MACROS_S */
