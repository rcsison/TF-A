/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>
#include <lib/extensions/sctlr2.h>

void sctlr2_enable(cpu_context_t *ctx)
{
	u_register_t reg;
	el3_state_t *state;

	state = get_el3state_ctx(ctx);

	/* Set the SCTLR2En_BIT bit in SCR_EL3 to enable access to
	 * SCTLR2_ELx registers.
	 */

	reg = read_ctx_reg(state, CTX_SCR_EL3);
	reg |= SCR_SCTLR2En_BIT;
	write_ctx_reg(state, CTX_SCR_EL3, reg);
}

void sctlr2_disable(cpu_context_t *ctx)
{
        u_register_t reg;
	el3_state_t *state;

	state = get_el3state_ctx(ctx);

	/* Clear the SCTLR2En_BIT in SCR_EL3 to disable access
	 * SCTLR2_ELx registers.
	 */

	reg = read_ctx_reg(state, CTX_SCR_EL3);
	reg &= ~SCR_SCTLR2En_BIT;
	write_ctx_reg(state, CTX_SCR_EL3, reg);
}
