/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <arch.h>
#include <arch_helpers.h>
#include <lib/extensions/pauth.h>

/*
 * gcc 14.2 and older have a bug where
 * `-march=armv8-a+pauth -mbranch-protection=standard` will produce code that
 * cannot run. The workaround is to pass at least -march=armv8.3-a+pauth.
 */
#if __GNUC__ <= 14
#if __GNUC_MINOR__ <= 2 && ARM_ARCH_MAJOR == 8 && ARM_ARCH_MINOR < 3
#error "Please set ARM_ARCH_MINOR to 3 or greater"
#endif
#endif

void pauth_disable_el1(void)
{
	write_sctlr_el1(read_sctlr_el1() & ~SCTLR_EnIA_BIT);
	isb(); /* usually called by caller, here it's for compatibility */
}

void pauth_disable_el3(void)
{
	write_sctlr_el3(read_sctlr_el3() & ~SCTLR_EnIA_BIT);
	isb(); /* usually called by caller, here it's for compatibility */
}

void enable_pauth_el2(void)
{
	u_register_t hcr_el2 = read_hcr_el2();
	/*
	 * For Armv8.3 pointer authentication feature, disable traps to EL2 when
	 *  accessing key registers or using pointer authentication instructions
	 *  from lower ELs.
	 */
	hcr_el2 |= (HCR_API_BIT | HCR_APK_BIT);

	write_hcr_el2(hcr_el2);
}
