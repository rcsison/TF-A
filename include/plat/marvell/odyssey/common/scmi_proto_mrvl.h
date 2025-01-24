/*
 * Marvell SCP/MCP Software
 * Copyright (c) 2021 Marvell.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

// SCMI MARVELL SPECIFIC CONFIG PROTOCOL
#ifndef __SCMI_PROTO_H__
#define __SCMI_PROTO_H__

#pragma once

#define ODY_FW_READ_REMOTE  1
#define ODY_FW_WRITE_REMOTE 2

#define XCPN_SCP (0)
#define XCPN_MCP (1)
#define XCPN_CCP (2)

#define SCMI_NSEC_CH (0)
#define SCMI_SEC_CH (1)

/* XCP cores use RAM WIN1 (virtual address 0x71000000) as mailboxes base
 * (see boot/ccp_mcp/product/odyssey/module/ody_scmi/include/internal/scmi.h).
 *
 * To "map" this virtual address to CPC_RAM_MEM, CCP code writes base/size
 * of mailboxes to XCP(0..2)_RAM_WIN(1), where base is SECURE_MAILBOX_SEG_START
 * (62 segment of CPC_RAM_MEM) and size is 2 (2 CPC_RAM_MEM segments are used
 * for secure + non-secure mailboxes).
 * See setup_cpc_ram() in boot/ccp_mcp/product/odyssey/module/cpc_ram/src/cpc_ram.c.
 *
 * As a consequnece of this "mapping" one is able to access RAM WIN1 (mailboxes area)
 * by reading/writing to specific area of CPC_RAM_MEM (HRM: 0x86D000400000).
 * In this specific case very first mailbox data start at:
 * CPC_RAM_MEM(0) + 62 * 64KB (size of single segment) = CPC_RAM_MEM(0) + 0x3E0000 =
 * 0x86D000400000 + 0x3E0000 = 0x86D0007E0000.
 *
 * XCP Mailboxes order is described in xcp_scmi_channels[] table within
 * boot/ccp_mcp/product/odyssey/module/ody_scmi/src/scmi_xcp.c.
 * See CHANNEL_MBOX_ADDR definition in ccp_mcp code to know how given mailbox
 * offset from base is calculated.
 *
 * Below offsets defines are calculated considering above information.
 */
#define SCMI_CH_SCP_SEC_ADDR  (0x3E0000) // 62x64KB + 0*64KB + 0*4*0x1000 + 0*0x1000;
#define SCMI_CH_SCP_NSEC_ADDR (0x3F0000) // 62x64KB + 1*64KB + 0*4*0x1000 + 0*0x1000;
#define SCMI_CH_MCP_SEC_ADDR  (0x3E4000) // 62x64KB + 0*64KB + 1*4*0x1000 + 0*0x1000;
#define SCMI_CH_MCP_NSEC_ADDR (0x3F4000) // 62x64KB + 1*64KB + 1*4*0x1000 + 0*0x1000;
#define SCMI_CH_CCP_SEC_ADDR  (0x3E8000) // 62x64KB + 0*64KB + 2*4*0x1000 + 0*0x1000;
#define SCMI_CH_CCP_NSEC_ADDR (0x3F8000) // 62x64KB + 1*64KB + 2*4*0x1000 + 0*0x1000;

#define ODY_FW_READ_NOT_STARTED 0
#define ODY_FW_READ_REQUEST     1
#define ODY_FW_READ_STARTED     2
#define ODY_FW_READ_COMPLETED   3
#define ODY_FW_READ_FAILED      4

#define ODY_FW_WRITE_NOT_STARTED 0
#define ODY_FW_WRITE_REQUEST     1
#define ODY_FW_WRITE_STARTED     2
#define ODY_FW_WRITE_COMPLETED   3
#define ODY_FW_WRITE_FAILED      4

#define MAX_FILE_SIZE (3 * 1024 * 1024) // 3 MBytes
/*assuming worst case i3c speed of 400KHz*/
#define I3C_MAX_TIME_OUT_SECS       (MAX_FILE_SIZE / ((400 * 1024) / 8))
#define I3C_MAX_TIME_OUT_MILLI_SECS (I3C_MAX_TIME_OUT_SECS * 1000)
#define I3C_MAX_TIME_OUT_MICRO_SECS (I3C_MAX_TIME_OUT_MILLI_SECS * 1000)

#define SCMI_BLOCKING_CALL	0
#define SCMI_NON_BLOCKING_CALL  1

#define I3C_UPLOAD_BLOCKING_CALL	SCMI_BLOCKING_CALL
#define I3C_UPLOAD_NON_BLOCKING_CALL	SCMI_NON_BLOCKING_CALL

typedef union ody_firmware_rw_config {
	uint64_t u[5];
	struct {
		uint64_t cmd : 8;
		uint64_t f_handle : 8;
		uint64_t rsvd : 48;
		uint64_t size;
		uint64_t dst;
		uint64_t src;
		uint64_t status;
	} s;
} ody_fw_rw_cfg_t;

enum {
	SCMI_PROTO_MRVL_VERSION = 0,
	SCMI_PROTO_MRVL_ATTRIBUTES = 1,
	SCMI_PROTO_MRVL_MESSAGE_ATTRIBUTES = 2,
	SCMI_PROTO_MRVL_FW_DOWNLOAD = 3,
	SCMI_PROTO_MRVL_FW_UPLOAD = 4,
	SCMI_PROTO_MRVL_KERNEL_BOOTED = 5,
	/*! Must be called first before any other TIM operation */
	SCMI_PROTO_MRVL_TIM_START = 6,
	/*! Return list of TIMs */
	SCMI_PROTO_MRVL_TIM_GET_TIM_LIST = 7,
	/*! Load a TIM */
	SCMI_PROTO_MRVL_TIM_LOAD = 8,
	/*! Retrieve keys from TIM, must be called after loading TIM */
	SCMI_PROTO_MRVL_GET_TIM_KEYS = 9,
	/*! Return version data from TIM, must be called after loading TIM */
	SCMI_PROTO_MRVL_GET_TIM_VERSION = 10,
	/*! Return list of files contained in TIM */
	SCMI_PROTO_MRVL_GET_TIM_FILE_LIST = 11,
	/*!
	 * Load one or more files specified in the TIM, must be called after
	 * loading TIM
	 */
	SCMI_PROTO_MRVL_TIM_DOWNLOAD_FILE = 12,
	/*! Upload a file and TIM (not implemented yet) */
	SCMI_PROTO_MRVL_UPLOAD_FILE = 13,
	/*! Must be called last after working with TIM */
	SCMI_PROTO_MRVL_TIM_DONE = 14,
	SCMI_PROTO_MRVL_TIM_ABORT = 15,
	SCMI_PROTO_MRVL_GET_TIME = 16,
	SCMI_PROTO_MRVL_DS_INIT_LUT = 17,
	SCMI_PROTO_MRVL_SEND_CPER = 18,
	SCMI_PROTO_MRVL_CMDS_NUM
};
#endif
