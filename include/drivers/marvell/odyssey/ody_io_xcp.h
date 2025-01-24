/*
 * Copyright (c) 2023 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#pragma once

#define ODY_XCP_SPEC_SIGNATURE 0xcadf1a9dbbc193fdULL

enum ody_xcp_state {
	ODY_XCP_S_IDLE,
	ODY_XCP_S_INIT,
	ODY_XCP_S_LOADED,
	ODY_XCP_S_ERROR,
};

struct ody_xcp_dev_state {
	uintptr_t dev_spec;
	char tim_name[32];
	void *tim_file_list;
	void *tim_file_list_entries;
	int tim_list_entry_index;
	int xcp_id;
	enum ody_xcp_state state;
	bool override_boot;
	bool secondary_boot;
} __aligned(8);

struct ody_xcp_dev_spec {
	io_block_spec_t spec;
	uint64_t signature;
	char tim_name[32];
	char file_name[32];
	uint64_t file_size;
	void *tim_file_list;
	void *tim_file_list_entries;
	int tim_list_entry_index;
	int xcp_id;
	enum ody_xcp_state state;
	bool file_address_secure;
	bool override_boot;
	bool secondary_boot;
} __aligned(8);

struct ody_xcp_dev_params {
	char tim_name[32];
	char file_name[32];
	bool override_boot;
	bool use_secondary;
};

enum ody_xcp_id {
	ODY_XCP_ID_SCP = 0,
	ODY_XCP_ID_MCP = 1,
	ODY_XCP_ID_CCP = 2,
};
