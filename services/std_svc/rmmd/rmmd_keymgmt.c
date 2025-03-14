/*
 * Copyright (c) 2022-2024, Arm Limited. All rights reserved.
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
 * Referring section 6.1-1.0-PUB-PCI Express Base Spec for
 * Enhanced configuration Address Mapping.
 */

#define BUS_NUMBER_SHIFT	20U
#define BUS_NUMBER_MASK		0xFF
#define DEVICE_NUMBER_SHIFT	0xF
#define DEVICE_NUMBER_MASK	0x1F
#define FUNCTION_NUMBER_SHIFT	0xC
#define FUNCTION_NUMBER_MASK	0x07
#define EXTENDED_REG_SHIFT	0x8
#define EXTENDED_REG_MASK	0xFFF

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

	bool keyset, dir;
	uint8_t bus_number, device_number, function_number;
	uint16_t extended_register_val;
	uint8_t stream_id, substream;

	/* Extract from ECAM address */
	bus_number = (ecam_address >> BUS_NUMBER_SHIFT) & BUS_NUMBER_MASK;
	device_number = (ecam_address >> DEVICE_NUMBER_SHIFT) & DEVICE_NUMBER_MASK;
	function_number = (ecam_address >> FUNCTION_NUMBER_SHIFT ) & FUNCTION_NUMBER_MASK;
	extended_register_val = (ecam_address >> EXTENDED_REG_SHIFT) & EXTENDED_REG_MASK;

	/* Extract keyset, dir, substream and stream ID */
	keyset = (ide_stream_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (ide_stream_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = ide_stream_info & STREAM_ID_MASK;
	substream = (ide_stream_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK;

	VERBOSE("bus = %d, device = %d, function = %d and register_val = %d\n", bus_number,
		device_number, function_number, extended_register_val);

	VERBOSE("keyset = %d, dir = %d, stream_id = %d and substream = %d\n", keyset, dir,
		 stream_id, substream);

	err = plat_rmmd_el3_ide_key_program(ecam_address, rp_id,
					ide_stream_info, ide_key_info_ptr);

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

	bool keyset, dir;
	uint8_t bus_number, device_number, function_number;
	uint16_t extended_register_val;
	uint8_t stream_id, substream;

	/* Extract from ECAM address */
	bus_number = (ecam_address >> BUS_NUMBER_SHIFT) & BUS_NUMBER_MASK;
	device_number = (ecam_address >> DEVICE_NUMBER_SHIFT) & DEVICE_NUMBER_MASK;
	function_number = (ecam_address >> FUNCTION_NUMBER_SHIFT ) & FUNCTION_NUMBER_MASK;
	extended_register_val = (ecam_address >> EXTENDED_REG_SHIFT) & EXTENDED_REG_MASK;

	/* Extract keyset, dir, substream and stream ID */
	keyset = (ide_stream_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (ide_stream_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = ide_stream_info & STREAM_ID_MASK;
	substream = (ide_stream_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK;

	VERBOSE("bus = %d, device = %d, function = %d and register_val = %d\n", bus_number,
		device_number, function_number, extended_register_val);

	VERBOSE("keyset = %d, dir = %d, stream_id = %d and substream = %d\n", keyset, dir,
		 stream_id, substream);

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

	bool keyset, dir;
	uint8_t bus_number, device_number, function_number;
	uint16_t extended_register_val;
	uint8_t stream_id, substream;

	/* Extract from ECAM address */
	bus_number = (ecam_address >> BUS_NUMBER_SHIFT) & BUS_NUMBER_MASK;
	device_number = (ecam_address >> DEVICE_NUMBER_SHIFT) & DEVICE_NUMBER_MASK;
	function_number = (ecam_address >> FUNCTION_NUMBER_SHIFT ) & FUNCTION_NUMBER_MASK;
	extended_register_val = (ecam_address >> EXTENDED_REG_SHIFT) & EXTENDED_REG_MASK;

	/* Extract keyset, dir, substream and stream ID */
	keyset = (ide_stream_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (ide_stream_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = ide_stream_info & STREAM_ID_MASK;
	substream = (ide_stream_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK;

	VERBOSE("bus = %d, device = %d, function = %d and register_val = %d\n", bus_number,
		device_number, function_number, extended_register_val);

	VERBOSE("keyset = %d, dir = %d, stream_id = %d and substream = %d\n", keyset, dir,
		 stream_id, substream);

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

int rmmd_el3_ide_km_poll(uintptr_t ecam_address, uintptr_t rp_id,
			 uintptr_t stream_id)
{
	int err;

	spin_lock(&rp_lock);

	/* TODO: Do validation of params */

	uint8_t bus_number, device_number, function_number;
	uint16_t extended_register_val;

	/* Extract from ECAM address */
	bus_number = (ecam_address >> BUS_NUMBER_SHIFT) & BUS_NUMBER_MASK;
	device_number = (ecam_address >> DEVICE_NUMBER_SHIFT) & DEVICE_NUMBER_MASK;
	function_number = (ecam_address >> FUNCTION_NUMBER_SHIFT ) & FUNCTION_NUMBER_MASK;
	extended_register_val = (ecam_address >> EXTENDED_REG_SHIFT) & EXTENDED_REG_MASK;

	if (stream_id > STREAM_ID_MASK) {
		ERROR("invalid stream_id input: %ld\n", stream_id);
		err = E_RMM_INVAL;
		goto exit_fn;
	}

	VERBOSE("bus = %d, device = %d, function = %d and register_val = %d\n", bus_number,
		device_number, function_number, extended_register_val);

	err = plat_rmmd_el3_ide_km_poll(ecam_address, rp_id, stream_id);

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

exit_fn:
	spin_unlock(&rp_lock);
	return err;
}
