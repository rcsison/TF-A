/*
 * Copyright (c) 2025, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdint.h>
#include <plat/arm/common/plat_acs_smc_handler.h>

#if PLAT_ARM_ACS_SMC_HANDLER
/*
 * Placeholder function forhandling ACS SMC calls.
 * return 0  till the handling is done.
 */
uintptr_t plat_arm_acs_smc_handler(uint64_t services, uint64_t arg0,
                 uint64_t arg1, uint64_t arg2)
{
	return 0;
}
#endif /* PLAT_ARM_ACS_SMC_HANDLER */
