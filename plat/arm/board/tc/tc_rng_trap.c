/*
 * Copyright (c) 2024, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>

#include <bl31/sync_handle.h>
#if TC_WITH_RSE_COMMS == 1
#include <drivers/arm/rse_comms.h>
#include <lib/psa/rse_platform_api.h>
#endif
#include <plat/common/plat_trng.h>

int plat_handle_rng_trap(uint64_t esr_el3, cpu_context_t *ctx)
{
	uint64_t entropy;

	/* extract the target register number from the exception syndrome */
	unsigned int rt = get_sysreg_iss_rt(esr_el3);

	/* ignore XZR accesses and writes to the register */
#if TC_WITH_RSE_COMMS == 1
	assert(rt != 31 && !is_sysreg_iss_write(esr_el3));
#else
	if (!plat_get_entropy(&entropy)) {
		ERROR("Failed to get entropy\n");
		panic();
	}
#endif

	/* Emulate RNDR and RNDRRS */
	gp_regs_t *gpregs = get_gpregs_ctx(ctx);

	write_ctx_reg(gpregs, entropy, rt);

	/*
	 * We successfully handled the trap, continue with the next
	 * instruction.
	 */
	return TRAP_RET_CONTINUE;
}
