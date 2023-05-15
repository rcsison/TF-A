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
	int ret;

	switch (flags) {
	case 0x0:				/* Operation Type */
		ret = 1;			/* cleans all of memory */
		break;
	case 0x1:				/* CPU Rendezvous */
		ret = 1;			/* CPU rendezvous required */
		break;
	case 0x2:				/* Latency */
	case 0x3:				/* Rate Limit */
	case 0x4:				/* Timeout */
		ret = 0;			/* "Not specified." */
		break;
	default:
		ret = PSCI_E_INVALID_PARAMS;
		break;
	}

	return ret;
}

int psci_clean_inv_memregion(uintptr_t base, uintptr_t length,
			     uint64_t timeout, uint32_t flags)
{
	return PSCI_E_NOT_SUPPORTED;
}
