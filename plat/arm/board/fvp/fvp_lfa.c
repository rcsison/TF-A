/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <plat/common/platform.h>
#include <tools_share/firmware_image_package.h>

/*
 * Define platform-specific numeric IDs for LFA FVP components.
 */
typedef enum {
	LFA_BL31_COMPONENT = 0,
	LFA_RMM_COMPONENT,
	LFA_MAX_DEFINED_COMPONENTS
} fvp_lfa_component_id_t;

static plat_lfa_component_info_t fvp_lfa_components[] = {
	{LFA_BL31_COMPONENT, UUID_EL3_RUNTIME_FIRMWARE_BL31},
#if ENABLE_RME
	{LFA_RMM_COMPONENT, UUID_REALM_MONITOR_MGMT_FIRMWARE},
#endif
};

int plat_lfa_get_components(plat_lfa_component_info_t **components)
{
	if (components == NULL) {
		return -EINVAL;
	}

	*components = fvp_lfa_components;
	return ARRAY_SIZE(fvp_lfa_components);
}
