/*
 * Copyright (c) 2021-2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>

#include <drivers/measured_boot/event_log/event_log.h>
#include <drivers/measured_boot/metadata.h>
#include <plat/arm/common/plat_arm.h>
#include <tools_share/zero_oid.h>


/* Event Log data */
#if TRANSFER_LIST
static uint8_t *event_log;
#else
static uint8_t event_log[PLAT_ARM_EVENT_LOG_MAX_SIZE];
#endif

/* FVP table with platform specific image IDs, names and PCRs */
const event_log_metadata_t fvp_event_log_metadata[] = {
	{ FW_CONFIG_ID, MBOOT_FW_CONFIG_STRING, PCR_0 },
	{ TB_FW_CONFIG_ID, MBOOT_TB_FW_CONFIG_STRING, PCR_0 },
	{ BL2_IMAGE_ID, MBOOT_BL2_IMAGE_STRING, PCR_0 },

	{ EVLOG_INVALID_ID, NULL, (unsigned int)(-1) } /* Terminator */
};

void bl1_plat_mboot_init(void)
{
	size_t event_log_max_size;

#if TRANSFER_LIST
	event_log_max_size = PLAT_ARM_BL1_EVENT_LOG_SIZE;

	event_log = transfer_list_event_log_init(secure_tl, &event_log_max_size);
	assert(event_log != NULL);
#else
	event_log_max_size = PLAT_ARM_EVENT_LOG_MAX_SIZE;
#endif

	event_log_init(event_log, event_log + event_log_max_size);
	event_log_write_header();
}

void bl1_plat_mboot_finish(void)
{
	int rc;
	size_t event_log_cur_size;

#if TRANSFER_LIST
	uint8_t *event_log_base;

	event_log_cur_size = event_log_get_cur_size(event_log);
	event_log_base = transfer_list_event_log_finish(
		secure_tl, (uintptr_t)event_log + event_log_cur_size);

	rc = event_log_base == NULL ? -1 : 0;
#else
	event_log_cur_size = event_log_get_cur_size(event_log);
	rc = arm_set_tb_fw_info((uintptr_t)event_log, event_log_cur_size,
				PLAT_ARM_EVENT_LOG_MAX_SIZE);
#endif

	if (rc != 0) {
		/*
		 * It is a fatal error because on FVP platform, BL2 software
		 * assumes that a valid Event Log buffer exist and it will use
		 * same Event Log buffer to append image measurements.
		 */
		panic();
	}
}
