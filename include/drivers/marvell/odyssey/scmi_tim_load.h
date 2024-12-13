/*
 * Marvell SCP/MCP Software
 * Copyright (C) 2023, Marvell.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdint.h>

#define TIM_FILENAME_MAX_LEN	(32)

enum scmi_tim_load_state {
	SCMI_TIM_FILE_STATE_IDLE,
	SCMI_TIM_FILE_STATE_START,
	SCMI_TIM_FILE_STATE_GET_TIM_LIST_WAIT_RESPONSE,
	SCMI_TIM_FILE_STATE_LOAD_TIM_WAIT_RESPONSE,
	SCMI_TIM_FILE_STATE_TIM_LOADED,
	SCMI_TIM_FILE_STATE_LOAD_TIM_RESPONSE,
	SCMI_TIM_FILE_STATE_GET_KEYS_WAIT_RESPONSE,
	SCMI_TIM_FILE_STATE_GET_KEYS_RESPONSE,
	SCMI_TIM_FILE_STATE_GET_FILE_INVENTORY_RECORDS,
	SCMI_TIM_FILE_STATE_GET_FILE_INVENTORY_RECORDS_RESPONSE,
	SCMI_TIM_FILE_STATE_GET_VERSION,
	SCMI_TIM_FILE_STATE_GET_VERSION_RESPONSE,
	SCMI_TIM_FILE_STATE_DOWNLOAD,
	SCMI_TIM_FILE_STATE_DOWNLOAD_RESPONSE,
	SCMI_TIM_FILE_STATE_DONE,
};

/*!
 * These status values are placed in the SCMI marvell status field to
 * indicate state and status.  Note that zero is NOT success.
 */
enum scmi_tim_load_status {
	SCMI_PROTO_MRVL_BUSY,
	/*! Start operation completed successfully */
	SCMI_PROTO_MRVL_START_READY,
	SCMI_PROTO_MRVL_TIM_LIST_READY,
	SCMI_PROTO_MRVL_TIM_LIST_UNAVAILABLE,
	/*! TIM successfully loaded into memory */
	SCMI_PROTO_TIM_READY,
	SCMI_PROTO_KEYS_READY,
	SCMI_PROTO_FIR_READY,
	SCMI_PROTO_VERSION_READY,
	SCMI_PROTO_LOAD_READY,
	/*! The following should match mtf_status + 0x80 */
	SCMI_PROTO_STATUS_SUCCESS = 0x80,
	SCMI_PROTO_STATUS_E_TIM_FILE_OFFSET = 0x80,
	SCMI_PROTO_STATUS_E_TIM_NOT_LOADED = 0x81,
	SCMI_PROTO_STATUS_E_INVALID_STATE = 0x82,
	SCMI_PROTO_STATUS_E_TIM_HEADER_INVALID = 0x83,
	SCMI_PROTO_STATUS_E_TIM_FAILS_SANITY_CHECKS = 0x84,
	SCMI_PROTO_STATUS_E_DIGITAL_SIGNATURE_MISSING = 0x85,
	SCMI_PROTO_STATUS_E_DIGITAL_SIGNATURE_MISMATCH = 0x86,
	SCMI_PROTO_STATUS_E_FILE_INVENTORY_MISSING = 0x87,
	SCMI_PROTO_STATUS_E_TIM_NAME_NOT_FOUND = 0x88,
	SCMI_PROTO_STATUS_E_TIM_HANDLE_NOT_FOUND = 0x89,
	SCMI_PROTO_STATUS_E_FILE_NOT_FOUND = 0x8a,
	SCMI_PROTO_STATUS_E_FILE_TOO_LARGE = 0x8b,
	SCMI_PROTO_STATUS_E_FILE_HASH_MISMATCH = 0x8c,
	SCMI_PROTO_STATUS_E_IO = 0x8d,
	SCMI_PROTO_STATUS_E_TIMEOUT = 0x8e,
	SCMI_PROTO_STATUS_E_NOMEM = 0x8f,
	SCMI_PROTO_STATUS_E_PARAM = 0x90,
	SCMI_PROTO_STATUS_E_NO_DEST_ADDRESS = 0x91,
	SCMI_PROTO_STATUS_E_NAME = 0x92,

	/* The following are various other scmi_load errors */
	SCMI_PROTO_STATUS_E_BAD_EVENT_DATA = 0xc0,
	/*! The amount of space allocated for a list of files is too small */
	SCMI_PROTO_STATUS_E_LIST_SPACE_TOO_SMALL = 0xc1,
	/*! Bad number of files in descriptor */
	SCMI_PROTO_STATUS_E_BAD_FILE_COUNT = 0xc2,
	SCMI_PROTO_STATUS_E_BAD_VERSION_DATA = 0xc3,
	SCMI_PROTO_STATUS_E_BAD_MTF_ERROR = 0xc4,
};

/*!
 * Per-file load status
 */
enum scmi_mrvl_file_load_status {
	SCMI_MRVL_FILE_LOAD_SUCCESS = 0,
	SCMI_MRVL_FILE_E_BAD_NAME,
	SCMI_MRVL_FILE_E_NOT_FOUND,
	SCMI_MRVL_FILE_E_TOO_LARGE,
	SCMI_MRVL_FILE_E_TOO_SMALL,
	SCMI_MRVL_FILE_E_LOAD_HASH_MISMATCH,
	SCMI_MRVL_FILE_E_LOAD_IO,
	SCMI_MRVL_FILE_E_OTHER,
};

typedef union ody_fw_tim_file_start {
	uint64_t u[5];
	struct {
		uint64_t cmd : 8;
		uint64_t rsvd_zero : 54;
		/*!
		 * Override the current boot device
		 */
		uint64_t override_boot : 1;
		/*!
		 * Use secondary boot method
		 */
		uint64_t secondary_boot : 1;
		/*!
		 * Size of file list in bytes
		 */
		uint64_t rsvd_zero2;
		/*!
		 * Address of array of ody_firmware_file_list_entry_t containing num_entries
		 * entries
		 */
		uint64_t rsvd_zero3;
		uint64_t rsvd_zero4;
		/*!
		 * Return status of operation (scmi_tim_load_status)
		 */
		uint64_t status;
	} s;
} ody_firmware_tim_file_start_t;

/*!
 * This is used to describe the name and/or file handle for TIMs and files
 * to be loaded.  This is per-file.
 */
typedef struct ody_fw_file_list_entry {
	/*! I3C file handle associated with file */
	uint32_t file_handle : 8;
	uint32_t rsvd_zero : 1;
	uint32_t use_file_handle : 1;
	uint32_t name_len : 6;
	/*! Note that this is type scmi_mrvl_file_load_status */
	uint32_t file_status : 16;
	union {
		enum scmi_mrvl_file_load_status status;
		uint32_t:32;
	};
	/*!
	 * Maximum size of file for request, actual size for response
	 */
	uint64_t size;
	/*!
	 * Destination load address
	 */
	uint64_t dst;
	/*!
	 * Execution start address
	 */
	uint64_t start_address;
	/*! Name of file */
	uint8_t name[32];
} ody_firmware_file_list_entry_t;

/*!
 * This describes a list of one or more TIMs or files to be loaded
 */
typedef union ody_fw_file_list {
	uint64_t u[5];
	struct {
		uint64_t cmd : 8;
		uint64_t rsvd : 8;
		uint64_t num_entries : 8;   /*! Number of file names/entries */
		uint64_t rsvd_zero2 : 40;
		/*!
		 * Size of file list in bytes
		 */
		uint64_t size;
		/*!
		 * Address of array of ody_firmware_file_list_entry_t containing num_entries
		 * entries
		 */
		uint64_t dst;
		uint64_t rsvd_zero3;
		/*!
		 * Return status of operation (scmi_tim_load_status)
		 */
		uint64_t status;
	} s;
} ody_firmware_file_list_t;

typedef union ody_fw_root_keys {
	uint64_t u[5];
	struct {
		uint64_t cmd : 8;
		uint64_t rsvd_zero : 48;
		uint64_t num_keys : 8;
		uint64_t size;
		/*!
		 * Address of array of four tim_signature_info data structures as
		 * defined in libtim.h.
		 */
		uint64_t dst;
		uint64_t rsvd_zero2;
		uint64_t status;
	} s;
} ody_firmware_root_keys_t;

/*!
 * This is used for both the request and the response.  The response will
 * fill in several fields.
 */
typedef union ody_fw_tim_file_descriptor {
	uint64_t u[7];
	struct {
		/*!
		 * Do not verify the specified file hash
		 */
		uint64_t ignore_hash : 1;
		/*!
		 * Use the destination address specified in the TIM instead of
		 * dst.
		 */
		uint64_t use_tim_load_address : 1;
		/*!
		 * Use the file handle instead of name
		 */
		uint64_t use_file_handle : 1;
		/*!
		 * Take measurement of file
		 */
		uint64_t measure_file : 1;
		/*!
		 * Length of name, must be 0 if file handle is used or 1..32 for name
		 */
		uint64_t name_length : 6;
		/*!
		 * Used in response to indicate file was loaded into memory
		 */
		uint64_t file_loaded : 1;
		/*!
		 * Set to 1 to indicate that the destination is secure
		 */
		uint64_t address_secure : 1;
		/*!
		 * See mod_tim_file.h mtf_status
		 */
		uint64_t file_status : 12;
		/*!
		 * TIM load index to use (not file handle!)
		 * NOTE: This is only 8 bits and the file index can be
		 * 32-bit.  Make sure TIMs only use lower 8 bits!
		 */
		uint64_t file_index : 8;
		/*!
		 * On entry, maximum allowed size of file to be loaded
		 * On return, actual size of file.
		 */
		uint64_t size : 32;
		/*!
		 * Execution start address
		 */
		uint64_t start_address;
		/*!
		 * Destination address to use if use_tim_load_address == 0
		 */
		uint64_t dst;
		/*!
		 * Name of file to load from file inventory record in TIM
		 */
		uint8_t name[TIM_FILENAME_MAX_LEN];
	} s;
} ody_firmware_tim_download_file_entry_t;

typedef union ody_fw_tim_download_file {
	uint64_t u[5];
	struct {
		uint64_t cmd : 8;
		/*! If descriptors are not used, use this file handle */
		uint64_t f_handle : 8;      /*! Not used if descriptors used */
		/*!
		 * Number of files descriptors, 0 for none
		 */
		uint64_t num_files : 8;
		/*! Ignore the hash when descriptors are not used (load_all=1) */
		uint64_t ignore_hash : 1;
		/*!
		 * Use TIM load address instead of dst address when descriptors not
		 * used (load_all = 1)
		 */
		uint64_t use_tim_load_address : 1;
		/*!
		 * Use file handle when descriptors not used, only one file will
		 * be loaded.
		 */
		uint64_t use_file_handle : 1;
		/*!
		 * Measure files when descriptors not used
		 */
		uint64_t measure_file : 1;
		uint64_t use_descriptors : 1;/*! Use descriptors */
		/*!
		 * Load all files specified in the TIM when no descriptors are used.
		 */
		uint64_t load_all : 1;
		uint64_t rsvd_zero : 6;
		/*!
		 * Alignment to use when descriptors not used for consecutive files
		 */
		uint64_t load_all_alignment : 32;
		/*!
		 * Maximum size for load when descriptors not used
		 */
		uint64_t size;
		/*!
		 * Destination address to start loading from for load all if
		 * use_tim_load_address is false.
		 */
		uint64_t dst;
		/*!
		 * Address of file descriptors of type
		 * ody_firmware_tim_download_file_entry_t
		 */
		uint64_t desc_addr;
		/*!
		 * Status of operation
		 */
		uint64_t status;
	} s;
} ody_firmware_tim_download_file_t;

