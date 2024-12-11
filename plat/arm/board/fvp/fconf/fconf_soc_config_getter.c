/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <common/debug.h>
#include <common/fdt_wrappers.h>
#include <libfdt.h>
#include <plat/common/platform.h>

#include <fconf_soc_config_getter.h>

struct gpt_lib_config_t gpt_lib_config;

int fconf_populate_gpt_lib_config(uintptr_t config)
{
	int err, node;

	/* Necessary to work with libfdt APIs */
	const void *dtb = (const void *)config;

	/*
	 * Find the offset of the node containing "arm,tpm_event_log"
	 * compatible property
	 */
	const char *compatible_str = "arm,arm_gpt_config";

	node = fdt_node_offset_by_compatible(dtb, -1, compatible_str);
	if (node < 0) {
		ERROR("FCONF: Can't find '%s' compatible in dtb\n",
			compatible_str);
		return node;
	}

	/* Retrieve GPT bitlock base address and size from the DTB */
	err = fdt_read_uint64(dtb, node, "gpt_bitlock_base",
				&gpt_lib_config.bitlock_base);
	if (err < 0) {
		ERROR("FCONF: Read cell failed for 'gpt_bitlock_%s'\n", "base");
		return err;
	}

	err = fdt_read_uint64(dtb, node, "gpt_bitlock_size",
				&gpt_lib_config.bitlock_size);
	if (err < 0) {
		ERROR("FCONF: Read cell failed for 'gpt_bitlock_%s'\n", "size");
	}

	return err;
}

FCONF_REGISTER_POPULATOR(SOC_CONFIG, gpt_lib_config,
			 fconf_populate_gpt_lib_config);
