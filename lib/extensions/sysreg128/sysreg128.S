/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <asm_macros.S>
#include <lib/extensions/sysreg128.h>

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
 * _mrrs - Move System register to two adjacent general-purpose
 * registers.
 * Instruction: MRRS <Xt>, <Xt+1>, (<systemreg>|S<op0>_<op1>_<Cn>_<Cm>_<op2>)
 *
 * Arguments/Opcode bit field:
 * xd	 : 64-bit name of the general-purpose base register.
 * regins: System register opcode.
 */
.macro _mrrs xd:req, regins:req
#if ENABLE_FEAT_D128 == 2
        mrs     x0, ID_AA64MMFR3_EL1
        tst     x0, #(ID_AA64MMFR3_EL1_D128_MASK << ID_AA64MMFR3_EL1_D128_SHIFT)
        cbnz    x0, 1f
        /* If FEAT_D128 is not implemented then use mrs */
        .inst   0xD5300000 | ((\xd) & 0x1f) | (\regins)
        ret
#endif
1:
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
        /* If FEAT_D128 is not implemented use msr, dont tamper
         * x0, x1 as they are used for mrrs */
#if ENABLE_FEAT_D128 == 2
        mrs     x2, ID_AA64MMFR3_EL1
        tst     x2, #(ID_AA64MMFR3_EL1_D128_MASK << ID_AA64MMFR3_EL1_D128_SHIFT)
        cbnz    x2, 1f
        /* if FEAT_D128 implemnted then use msr */
        .inst   0xD5100000 | ((\xd) & 0x1f) | (\regins)
        ret
#endif
1:
        .inst   0xD5500000 | ((\xd) & 0x1f) | (\regins)
.endm

func read_par_el1
        _mrrs   0, 0x187400 /* S3_0_C7_C4_0 */
        ret
endfunc read_par_el1

func write_par_el1
        _msrr   0, 0x187400
        ret
endfunc write_par_el1

func read_ttbr0_el1
        _mrrs   0, 0x182000 /* S3_0_C2_C0_0 */
        ret
endfunc read_ttbr0_el1

func write_ttbr0_el1
        _msrr 0, 0x182000
        ret
endfunc write_ttbr0_el1

func read_ttbr1_el1
        _mrrs 0, 0x182020 /* S3_0_C2_C0_1 */
        ret
endfunc read_ttbr1_el1

func write_ttbr1_el1
        _msrr 0, 0x182020
        ret
endfunc write_ttbr1_el1

func read_ttbr0_el2
        _mrrs 0, 0x1C2000 /* S3_4_C2_C0_0 */
        ret
endfunc read_ttbr0_el2

func write_ttbr0_el2
        _msrr 0, 0x1C2000
        ret
endfunc write_ttbr0_el2

func read_ttbr1_el2
        _mrrs 0, 0x1C2020 /* S3_4_C2_C0_1 */
        ret
endfunc read_ttbr1_el2

func write_ttbr1_el2
        _msrr 0, 0x1C2020
        ret
endfunc write_ttbr1_el2

func read_vttbr_el2
        _mrrs 0, 0x1C2100 /* S3_4_C2_C1_0 */
        ret
endfunc read_vttbr_el2

func write_vttbr_el2
        _msrr 0, 0x1C2100
        ret
endfunc write_vttbr_el2

func read_rcwmask_el1
        _mrrs 0, 0x18D0C0 /* S3_0_C13_C0_6 */
        ret
endfunc read_rcwmask_el1

func write_rcwmask_el1
        _msrr 0, 0x18D0C0
        ret
endfunc write_rcwmask_el1

func read_rcwsmask_el1
        _mrrs 0, 0x18D060 /* S3_0_C13_C0_3 */
        ret
endfunc read_rcwsmask_el1

func write_rcwsmask_el1
        _msrr 0, 0x18D060
        ret
endfunc write_rcwsmask_el1
