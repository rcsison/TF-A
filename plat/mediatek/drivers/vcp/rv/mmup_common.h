/*
 * Copyright (c) 2023, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

int mmup_smc_mmup_init(uint64_t reserved_dram_size, uint64_t img_start_addr,
	uint64_t ld_size, uint64_t fw_size, uint64_t dram_img_addr, uint64_t dram_img_size);
int mmup_smc_rstn_set(uint64_t boot_ok);
int mmup_smc_rstn_clr(uint64_t do_restore);
