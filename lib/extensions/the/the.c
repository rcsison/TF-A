/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>
#include <lib/extensions/the.h>

void the_enable(cpu_context_t *ctx)
{
	u_register_t reg;
	el3_state_t *state;

	state = get_el3state_ctx(ctx);

	/* Set the RCWMASKEn bit in SCR_EL3 to enable access to RCWMASK_EL1
	 * and RCWSMASK_EL1 registers.
	 */

	reg = read_ctx_reg(state, CTX_SCR_EL3);
	reg |= SCR_RCWMASKEn_BIT;
	write_ctx_reg(state, CTX_SCR_EL3, reg);
}

void the_disable(cpu_context_t *ctx)
{
        u_register_t reg;
	el3_state_t *state;

	state = get_el3state_ctx(ctx);

	/* Clear the RCWMASKEn bit in SCR_EL3 to disable access to RCWMASK_EL1
	 * and RCWSMASK_EL1 registers.
	 */

	reg = read_ctx_reg(state, CTX_SCR_EL3);
	reg &= ~SCR_RCWMASKEn_BIT;
	write_ctx_reg(state, CTX_SCR_EL3, reg);
}
