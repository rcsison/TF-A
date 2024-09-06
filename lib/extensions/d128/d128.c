/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>
#include <lib/extensions/d128.h>

void d128_enable(cpu_context_t *ctx)
{
	u_register_t reg;
	el3_state_t *state;

	state = get_el3state_ctx(ctx);

	/* Set the D128En bit in SCR_EL3 to enable access to:
         * TTBR0_EL1, TTBR1_EL1, RCWMASK_EL1, RCWSMASK_EL1, PAR_EL1 and
         * TTBR1_EL2, TTBR0_EL2 and VTTBR_EL2 registers.
	 */

	reg = read_ctx_reg(state, CTX_SCR_EL3);
	reg |= SCR_D128En_BIT;
	write_ctx_reg(state, CTX_SCR_EL3, reg);
}

void d128_disable(cpu_context_t *ctx)
{
        u_register_t reg;
	el3_state_t *state;

	state = get_el3state_ctx(ctx);

	/* Clear the D128En bit in SCR_EL3 to disable access to:
         * TTBR0_EL1, TTBR1_EL1, RCWMASK_EL1, RCWSMASK_EL1, PAR_EL1 and
         * TTBR1_EL2, TTBR0_EL2 and VTTBR_EL2 registers.
	 */

	reg = read_ctx_reg(state, CTX_SCR_EL3);
	reg &= ~SCR_D128En_BIT;
	write_ctx_reg(state, CTX_SCR_EL3, reg);
}
