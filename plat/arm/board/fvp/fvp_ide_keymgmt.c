/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <string.h>

#include <plat/common/platform.h>

#define DIR_BIT_SHIFT		0xB
#define KEYSET_BIT_SHIFT	0xC
#define STREAM_ID_MASK		0xFF
#define SUBSTREAM_MASK		0x7
#define SUBSTREAM_SHIFT		0x8
#define READ			0x0
#define WRITE			0x1

int plat_rmmd_el3_ide_key_program(uintptr_t ecam_address, bool root_port_id,
				  uintptr_t ide_stream_info)
{
	/* placeholder to add further implementation */

	//bool keyset, dir;
	//uint8_t stream_id, substream;

	/* Extract keyset, dir, substream and stream ID */
/*	keyset = (stream_key_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (stream_key_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = stream_key_info & STREAM_ID_MASK;
	substream = (stream_key_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK; */


	return 0;
}

int plat_rmmd_el3_ide_key_set_go(uintptr_t ecam_address, bool root_port_id,
				 uintptr_t ide_stream_info)
{
	/* placeholder to add further implementation */

	//bool keyset, dir;
	//uint8_t stream_id, substream;

	/* Extract keyset, dir, substream and stream ID */
/*	keyset = (stream_key_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (stream_key_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = stream_key_info & STREAM_ID_MASK;
	substream = (stream_key_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK; */

	return 0;
}

int plat_rmmd_el3_ide_key_set_stop(uintptr_t ecam_address, bool root_port_id,
				   uintptr_t ide_stream_info)
{
	/* placeholder to add further implementation */

	//bool keyset, dir;
	//uint8_t stream_id, substream;

	/* Extract keyset, dir, substream and stream ID */
/*	keyset = (stream_key_info >> KEYSET_BIT_SHIFT) & 0x1;
	dir = (stream_key_info >> DIR_BIT_SHIFT) & 0x1;
	stream_id = stream_key_info & STREAM_ID_MASK;
	substream = (stream_key_info >> SUBSTREAM_SHIFT) & SUBSTREAM_MASK; */

	return 0;
}
