/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_IO_STORAGE_H__
#define __ODY_IO_STORAGE_H__

#include <drivers/io/io_storage.h>

#ifdef NT_FW_CONFIG
# define TIM_SPEC_NT_FW_CONFIG	3
# define TIM_NUM_SPECS		4
# define XCP_NUM_SPECS		4
#else
# define TIM_NUM_SPECS		3
# define XCP_NUM_SPECS		3
#endif

#define TIM_NAME_LENGTH         32
#define ODY_XCP_SIGNATURE	(0xcadf1a9dbbc193fdULL)

typedef struct ody_xcp_spec_info {
	io_block_spec_t spec;
	uint64_t signature;
	char tim_name[TIM_NAME_LENGTH];
	char file_name[TIM_NAME_LENGTH];
	unsigned int image_id;
} ody_xcp_spec_info_t;

int plat_read_xcp(int boot_type, unsigned int image_id,
		  uintptr_t dev_handle, uintptr_t *image_spec);
#endif
