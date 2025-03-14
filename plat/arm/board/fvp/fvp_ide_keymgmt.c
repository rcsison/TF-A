/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <string.h>

#include <plat/common/platform.h>

int fvp_rmmd_el3_ide_key_program(uintptr_t ecam_address, bool root_port_id,
				  uintptr_t ide_stream_info, rp_ide_key_info_t *ide_key_info_ptr)
{
	/* placeholder to add further implementation */


	return 0;
}

int fvp_rmmd_el3_ide_key_set_go(uintptr_t ecam_address, bool root_port_id,
				 uintptr_t ide_stream_info)
{
	/* placeholder to add further implementation */
	return 0;
}

int fvp_rmmd_el3_ide_key_set_stop(uintptr_t ecam_address, bool root_port_id,
				   uintptr_t ide_stream_info)
{
	/* placeholder to add further implementation */

	return 0;
}

int fvp_rmmd_el3_ide_km_poll(uintptr_t ecam_address, bool root_port_id,
				   uintptr_t ide_stream_info)
{
	/* placeholder to add further implementation */

	return 0;
}

int (*plat_rmmd_el3_ide_key_program)(uintptr_t ecam_address, bool root_port_id,
				uintptr_t ide_stream_info,
				rp_ide_key_info_t *ide_key_info_ptr) = fvp_rmmd_el3_ide_key_program;


int (*plat_rmmd_el3_ide_key_set_go)(uintptr_t ecam_address, bool root_port_id,
				 uintptr_t ide_stream_info) = fvp_rmmd_el3_ide_key_set_go;

int (*plat_rmmd_el3_ide_key_set_stop)(uintptr_t ecam_address, bool root_port_id,
				uintptr_t ide_stream_info) = fvp_rmmd_el3_ide_key_set_stop;

int (*plat_rmmd_el3_ide_km_poll)(uintptr_t ecam_address, bool root_port_id,
			uintptr_t ide_stream_info) = fvp_rmmd_el3_ide_km_poll;
