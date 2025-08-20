/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>

void cpa2_enable_el3(void)
{
        if (is_feat_cpa2_supported()) {
                write_sctlr2_el3(read_sctlr2_el3() | SCTLR2_CPTA_BIT |
                                 SCTLR2_CPTM_BIT);
        }
}
