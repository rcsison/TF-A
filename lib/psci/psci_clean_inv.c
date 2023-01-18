/*
 * Copyright (c) 2023, ARM Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <limits.h>

#include <lib/utils.h>

#include "psci_private.h"

int psci_clean_inv_memregion_attributes(uint32_t flags)
{
	return PSCI_E_NOT_SUPPORTED;
}

int psci_clean_inv_memregion(uintptr_t base, uintptr_t length,
			     uint64_t timeout, uint32_t flags)
{
	return PSCI_E_NOT_SUPPORTED;
}
