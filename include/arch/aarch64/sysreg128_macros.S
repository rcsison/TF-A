/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef SYSREG128_MACROS_S
#define SYSREG128_MACROS_S

#if ENABLE_FEAT_D128

/*
 * _test_sysreg128 - Set flags if FEAT_SYSREG128 is enabled at runtime
 *
 * Arguments:
 * reg: Register for temporary use.
 *
 * Clobbers: reg
 */
.macro _test_sysreg128 reg:req
    mrs     \reg, ID_AA64ISAR2_EL1
    tst     \reg, #(ID_AA64ISAR2_SYSREG128_MASK << ID_AA64ISAR2_SYSREG128_SHIFT)
.endm

#endif /* ENABLE_FEAT_D128 */
#endif /* SYSREG128_MACROS_S */
