/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef FCONF_SOC_CONFIG_GETTER_H
#define FCONF_SOC_CONFIG_GETTER_H

#include <lib/fconf/fconf.h>

/* SOC Firmware Config related getter */
#define soc_config__gpt_lib_config_getter(prop) gpt_lib_config.prop

struct gpt_lib_config_t {
	uintptr_t bitlock_base;
	size_t bitlock_size;
};

int fconf_populate_gpt_lib_config(uintptr_t config);

extern struct gpt_lib_config_t gpt_lib_config;

#endif /* FCONF_SOC_CONFIG_GETTER_H */
