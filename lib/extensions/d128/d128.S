/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <asm_macros.S>
#include <lib/extensions/d128.h>

        .arch armv9.3-a+d128
        .global read_par_el1
        .global write_par_el1
        .global read_ttbr0_el1
        .global write_ttbr0_el1
        .global read_ttbr1_el1
        .global write_ttbr1_el1
        .global read_ttbr0_el2
        .global write_ttbr0_el2
        .global read_vttbr_el2
        .global write_vttbr_el2
        .global read_rcwmask_el1
        .global write_rcwmask_el1
        .global read_rcwsmask_el1
        .global write_rcwsmask_el1

/*
 * ARMv8 ARM reserves the following encoding for system registers:
 * (Ref: ARMv8 ARM, Section: "System instruction class encoding overview",
 *  C5.1, version:ARM DDI 0487K.a)
 *	[20-19] : Op0
 *	[18-16] : Op1
 *	[15-12] : CRn
 *	[11-8]  : CRm
 *	[7-5]   : Op2
 *
 * #define op0_shift	19
 * #define op1_shift	16
 * #define CRn_shift	12
 * #define CRm_shift	8
 * #define op2_shift	5
 *
 * #define SYS_REG(op0, op1, crn, crm, op2) \
 *	((op0) << op0_shift) | ((op1) << op1_shift) | \
 *	((crn) << CRn_shift) | ((crm) << CRm_shift) | \
 *	((op2) << op2_shift)
 */

/*
 * _mrrs - Move System register to two adjacent general-purpose
 * registers.
 * Instruction: MRRS <Xt>, <Xt+1>, (<systemreg>|S<op0>_<op1>_<Cn>_<Cm>_<op2>)
 *
 * Arguments/Opcode bit field:
 * xd	 : 64-bit name of the general-purpose base register.
 * regins: System register opcode.
 */
.macro _mrrs xd:req, regins:req
        .inst   0xD5700000 | ((\xd) & 0x1f) | (\regins)
.endm

/*
 * _msrr - Move two adjacent general-purpose registers to System register.
 * Instruction: MSRR (<systemreg>|S<op0>_<op1>_<Cn>_<Cm>_<op2>), <Xt>, <Xt+1>
 *
 * Arguments/Opcode bit field:
 * xd	 : 64-bit name of the general-purpose base register.
 * regins: System register opcode.
 */
.macro _msrr xd:req, regins:req
        .inst   0xD5500000 | ((\xd) & 0x1f) | (\regins)
.endm

func read_par_el1
        _mrrs   0, 0x187400 /* SYS_REG(3, 0, 7, 4, 0) */
        ret
endfunc read_par_el1

func write_par_el1
        _msrr   0, 0x187400
        ret
endfunc write_par_el1

func read_ttbr0_el1
        _mrrs   0, 0x182000 /* SYS_REG(3, 0, 2, 0, 0) */
        ret
endfunc read_ttbr0_el1

func write_ttbr0_el1
        _msrr 0, 0x182000
        ret
endfunc write_ttbr0_el1

func read_ttbr1_el1
        _mrrs 0, 0x182020 /* SYS_REG(3, 0, 2, 0, 1) */
        ret
endfunc read_ttbr1_el1

func write_ttbr1_el1
        _msrr 0, 0x182020
        ret
endfunc write_ttbr1_el1

func read_ttbr0_el2
        _mrrs 0, 0x1C2000 /* SYS_REG(3, 4, 2, 0, 0) */
        ret
endfunc read_ttbr0_el2

func write_ttbr0_el2
        _msrr 0, 0x1C2000
        ret
endfunc write_ttbr0_el2

func read_ttbr1_el2
        _mrrs 0, 0x1C2020 /* SYS_REG(3, 4, 2, 0, 1) */
        ret
endfunc read_ttbr1_el2

func write_ttbr1_el2
        _msrr 0, 0x1C2020
        ret
endfunc write_ttbr1_el2

func read_vttbr_el2
        _mrrs 0, 0x1C2100 /* SYS_REG(3, 4, 2, 1, 0) */
        ret
endfunc read_vttbr_el2

func write_vttbr_el2
        _msrr 0, 0x1C2100
        ret
endfunc write_vttbr_el2

func read_rcwmask_el1
        _mrrs 0, 0x18D0C0 /* SYS_REG(3, 0, 13, 0, 6) */
        ret
endfunc read_rcwmask_el1

func write_rcwmask_el1
        _msrr 0, 0x18D0C0
        ret
endfunc write_rcwmask_el1

func read_rcwsmask_el1
        _mrrs 0, 0x18D060 /* SYS_REG(3, 0, 13, 0, 3) */
        ret
endfunc read_rcwsmask_el1

func write_rcwsmask_el1
        _msrr 0, 0x18D060
        ret
endfunc write_rcwsmask_el1