/*
 * Copyright (c) 2022-2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <common/debug.h>
#include <lib/spinlock.h>
#include <plat/common/platform.h>
#include "rmmd_private.h"
#include <services/rmmd_svc.h>
#include <smccc_helpers.h>

/*
 * Currently we have a global lock for the RPs in the system.
 * Can be made specific to RP or even Stream ID in future.
 */
static spinlock_t rp_lock;

int rmmd_el3_ide_key_program(uintptr_t ecam_address, uintptr_t rp_id,
			     uintptr_t ide_stream_info, rp_ide_key_info_t *ide_key_info_ptr)
{
	int err;
	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	err = plat_rmmd_el3_ide_key_program(ecam_address, rp_id, ide_stream_info);

	switch (err) {
	case 0:
		err = E_RMM_OK;
		break;
	case -EAGAIN:
		err = E_RMM_AGAIN;
		break;
	case -EINVAL:
		err = E_RMM_INVAL;
		break;
	default:
		ERROR("Failed to program the key successfully: %d.\n", err);
		err = E_RMM_FAULT;
	}

	spin_unlock(&rp_lock);
	return err;
}

int rmmd_el3_ide_key_set_go(uintptr_t ecam_address, uintptr_t rp_id,
			    uintptr_t ide_stream_info)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	err = plat_rmmd_el3_ide_key_set_go(ecam_address, rp_id, ide_stream_info);

	switch (err) {
	case 0:
		err = E_RMM_OK;
		break;
	case -EAGAIN:
		err = E_RMM_AGAIN;
		break;
	case -EINVAL:
		err = E_RMM_INVAL;
		break;
	default:
		ERROR("Failed to set the key successfully: %d.\n", err);
		err = E_RMM_FAULT;
	}

	spin_unlock(&rp_lock);
	return err;

}

int rmmd_el3_ide_key_set_stop(uintptr_t ecam_address, uintptr_t rp_id,
			    uintptr_t ide_stream_info)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	err = plat_rmmd_el3_ide_key_set_stop(ecam_address, rp_id, ide_stream_info);

	switch (err) {
	case 0:
		err = E_RMM_OK;
		break;
	case -EAGAIN:
		err = E_RMM_AGAIN;
		break;
	case -EINVAL:
		err = E_RMM_INVAL;
		break;
	default:
		ERROR("Failed to program the key successfully: %d.\n", err);
		err = E_RMM_FAULT;
	}

	spin_unlock(&rp_lock);
	return err;
}

