/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>

void mec_init(void)
{
	if (is_feat_mec_supported()) {
		/* Enable MEC at EL3 and initialize MECID register */
		write_sctlr2_el3(read_sctlr2_el3() | SCTLR2_EMEC_BIT);
		write_mecid_rl_a_el3(MECID_RL_A_EL3_INIT_VAL);
		
		/* Enable MEC at EL2 and initialize MECID registers */
		write_sctlr2_el2(read_sctlr2_el2() | SCTLR2_EMEC_BIT);
		write_mecid_p1_el2(MECID_P1_EL2_INIT_VAL);
		write_mecid_a1_el2(MECID_A1_EL2_INIT_VAL);
	}
}
