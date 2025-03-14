/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include "rmmd_private.h"
#include <common/debug.h>
#include <lib/spinlock.h>
#include <plat/common/platform.h>
#include <services/rmmd_svc.h>
#include <smccc_helpers.h>

#define DIR_BIT_SHIFT		0xB
#define KEYSET_BIT_SHIFT	0xC
#define STREAM_ID_MASK		0xFF
#define SUBSTREAM_MASK		0x7
#define SUBSTREAM_SHIFT		0x8
#define READ			0x0
#define WRITE			0x1
#define STREAM_ID_MAX		32U
#define SUBSTREAM_MAX		3U

/*
 * Currently we have a global lock for the RPs in the system.
 * Can be made specific to RP or even Stream ID in future.
 */
static spinlock_t rp_lock;

int rmmd_el3_ide_key_program(uintptr_t ecam_address, uintptr_t rp_id,
			     uintptr_t ide_stream_info, rp_ide_key_info_t *ide_key_info_ptr,
			     uintptr_t request_id, uintptr_t cookie)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	bool keyset, dir;
	uint8_t stream_id, substream;

	/* Extract keyset, dir, substream and stream ID */
	keyset = (ide_stream_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (ide_stream_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = ide_stream_info & STREAM_ID_MASK;
	substream = (ide_stream_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK;

	if ((stream_id >= STREAM_ID_MASK) || (substream >= SUBSTREAM_MAX)) {
		ERROR("invalid input: stream_id = %d, substream = %d\n", stream_id, substream);
		err = E_RMM_INVAL;
		goto exit_fn;
	}

	VERBOSE("ecam address = %ld and rootport_id = %ld\n", ecam_address, rp_id);

	VERBOSE("keyset = %d, dir = %d, stream_id = %d and substream = %d\n", keyset, dir,
		 stream_id, substream);

	err = plat_rmmd_el3_ide_key_program(ecam_address, rp_id, ide_stream_info,
					    ide_key_info_ptr, request_id, cookie);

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

exit_fn:
	spin_unlock(&rp_lock);
	return err;
}

int rmmd_el3_ide_key_set_go(uintptr_t ecam_address, uintptr_t rp_id,
			    uintptr_t ide_stream_info, uintptr_t request_id,
			    uintptr_t cookie)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	bool keyset, dir;
	uint8_t stream_id, substream;

	/* Extract keyset, dir, substream and stream ID */
	keyset = (ide_stream_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (ide_stream_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = ide_stream_info & STREAM_ID_MASK;
	substream = (ide_stream_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK;

	if ((stream_id >= STREAM_ID_MASK) || (substream >= SUBSTREAM_MAX)) {
		ERROR("invalid input: stream_id = %d, substream = %d\n", stream_id, substream);
		err = E_RMM_INVAL;
		goto exit_fn;
	}

	VERBOSE("ecam address = %ld and rootport_id = %ld\n", ecam_address, rp_id);

	VERBOSE("keyset = %d, dir = %d, stream_id = %d and substream = %d\n", keyset, dir,
		 stream_id, substream);

	err = plat_rmmd_el3_ide_key_set_go(ecam_address, rp_id, ide_stream_info,
					   request_id, cookie);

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

exit_fn:
	spin_unlock(&rp_lock);
	return err;
}

int rmmd_el3_ide_key_set_stop(uintptr_t ecam_address, uintptr_t rp_id,
			      uintptr_t ide_stream_info, uintptr_t request_id,
			      uintptr_t cookie)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	bool keyset, dir;
	uint8_t stream_id, substream;

	/* Extract keyset, dir, substream and stream ID */
	keyset = (ide_stream_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (ide_stream_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = ide_stream_info & STREAM_ID_MASK;
	substream = (ide_stream_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK;

	if ((stream_id >= STREAM_ID_MASK) || (substream >= SUBSTREAM_MAX)) {
		ERROR("invalid input: stream_id = %d, substream = %d\n", stream_id, substream);
		err = E_RMM_INVAL;
		goto exit_fn;
	}

	VERBOSE("ecam address = %ld and rootport_id = %ld\n", ecam_address, rp_id);

	VERBOSE("keyset = %d, dir = %d, stream_id = %d and substream = %d\n", keyset, dir,
		 stream_id, substream);

	err = plat_rmmd_el3_ide_key_set_stop(ecam_address, rp_id, ide_stream_info,
					     request_id, cookie);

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

exit_fn:
	spin_unlock(&rp_lock);
	return err;
}

int rmmd_el3_ide_km_pull_response(uintptr_t ecam_address, uintptr_t rp_id)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	VERBOSE("ecam address = %ld, rootport_id = %ld\n", ecam_address, rp_id);

	err = plat_rmmd_el3_ide_km_pull_response(ecam_address, rp_id);

	switch (err) {
	case 0:
		err = E_RMM_OK;
		break;
	case -EINPROGRESS:
		err = E_RMM_IN_PROGRESS;
		break;
	case -EINVAL:
		err = E_RMM_INVAL;
		break;
	case -ENOENT:
		err = E_RMM_NO_PEND_REQ;
		break;
	default:
		ERROR("Failed to set the key successfully: %d.\n", err);
		err = E_RMM_FAULT;
	}

	spin_unlock(&rp_lock);
	return err;
}
