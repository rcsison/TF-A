/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef RPI3_MEASURED_BOOT_H
#define RPI3_MEASURED_BOOT_H

#include <stdint.h>

#include <arch_helpers.h>

void bl2_mboot_eventlog_init(u_register_t arg2, u_register_t arg3);

int rpi3_set_nt_fw_info(size_t log_size, uintptr_t *ns_log_addr);

#endif /* RPI3_MEASURED_BOOT_H */
