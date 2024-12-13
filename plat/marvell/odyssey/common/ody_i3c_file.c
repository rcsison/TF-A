/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch_helpers.h>
#include <string.h>
#include <limits.h>
#include <assert.h>
#include <debug.h>
#include <drivers/delay_timer.h>
#include <ody-arch.h>
#include "ody-csr-plat.h"
#include "ody-csrs-cpc.h"
#include "ody-csrs-xcp.h"
#include "ody-csr.h"
#include <scmi_file_handle.h>
#include <scmi_proto_mrvl.h>

#define CHANNEL_FREE 1

typedef union {
	uint32_t u;
	struct {
		uint32_t channel_free : 1;  /* Set if channel is free */
		uint32_t channel_error : 1; /* Channel error? */
		uint32_t rsvd_mbz : 30;     /* Must be zero */
	} s;
} scmi_chan_status_t;

typedef union {
	uint32_t u;
	struct {
		uint32_t message_id : 8;    /* SCMI Message ID */
		uint32_t message_type : 2;  /* SCMI Message Type */
		uint32_t protocol_id : 8;   /* SCMI Protocol ID */
		uint32_t token : 10;        /* SCMI Token */
		uint32_t reserved : 4;      /* Reserved by SCMI, must be zero */
	} s;
} scmi_header_t;

typedef union {
	uint32_t u[16]; /* Room for 7 word header and 9 words of payload. Can be resized */
	struct {
		uint32_t rsvd1_mbz;         /* 0x00: Must be zero */
		scmi_chan_status_t status;  /* 0x04: Channel status */
		uint64_t rsvd2_mbz;         /* 0x08: Must be zero */
		uint32_t flags;             /* 0x10: Flags, unused by EBF */
		uint32_t length;            /* 0x14: Length */
		scmi_header_t header;       /* 0x18: Message header */
		uint32_t payload[0];        /* 0x1c: SCMI Message payload */
	} s;
} scmi_mailbox_t;

int32_t get_ch_addr(uint32_t xcpn, int is_sec)
{
	int32_t ch_addr = 0;

	if ((xcpn == XCPN_SCP) && (is_sec == SCMI_SEC_CH))
		ch_addr = SCMI_CH_SCP_SEC_ADDR;
	else if ((xcpn == XCPN_SCP) && (is_sec == SCMI_NSEC_CH))
		ch_addr = SCMI_CH_SCP_NSEC_ADDR;
	else if ((xcpn == XCPN_MCP) && (is_sec == SCMI_SEC_CH))
		ch_addr = SCMI_CH_MCP_SEC_ADDR;
	else if ((xcpn == XCPN_MCP) && (is_sec == SCMI_NSEC_CH))
		ch_addr = SCMI_CH_MCP_NSEC_ADDR;
	else if ((xcpn == XCPN_CCP) && (is_sec == SCMI_SEC_CH))
		ch_addr = SCMI_CH_CCP_SEC_ADDR;
	else if ((xcpn == XCPN_CCP) && (is_sec == SCMI_NSEC_CH))
		ch_addr = SCMI_CH_CCP_NSEC_ADDR;
	else {
		WARN("invalid XCPN id\n");
		return -1;
	}
	return ch_addr;
}

/**
 * Called to download the file from remote
 * using I3C as the physical media and SCMI as
 * the application layer.
 *
 * @param xcpn - xcp core id
 * @aparam is_sec - secure or non secure
 * @param file_handle - file to be downloaded
 * @param dest_ptr - file downloaded to dest_ptr
 * @param size - size of the file if it is known already. otherwise 0.
 *
 * @return file length downloaded on success, negative on failure
 */
int scmi_download_file(int xcpn, int is_sec, int file_handle, uint64_t dest, uint64_t size)
{
	int32_t ch_addr = 0;
	uint8_t status_printed = 0;

	VERBOSE("in %s\n", __func__);

	VERBOSE("I3C file download, file handle::%d destination::%lx\n", file_handle, dest);

	ody_fw_rw_cfg_t i3c_fw_cfg;

	ch_addr = get_ch_addr(xcpn, is_sec);
	if (ch_addr < 0) {
		WARN("invalid channel address\n");
		return -1;
	}

	/* when downloading firmware from secure world like EBF, ATF use this address */
	volatile scmi_mailbox_t *mailbox = ((void *)(long)(ODY_CPC_RAM_MEMX(ch_addr / 8)));

	/* Package the I3C FW config as a payload to SCMI message  */
	VERBOSE("Building SCMI message for I3C firmware download config as payload\n");
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;       /* No flags */
	mailbox->s.length = sizeof(ody_fw_rw_cfg_t);

	scmi_header_t header;

	header.u = 0;
	header.s.token = 0; /* Unused */
	header.s.protocol_id = 0xb0; /* MRVL implementation defined */
	header.s.message_type = 0x00; /* Command message */
	header.s.message_id = SCMI_PROTO_MRVL_FW_DOWNLOAD; /* firmware download */
	mailbox->s.header.u = header.u;

	/* fill the i3c firmware config for download details*/
	i3c_fw_cfg.s.cmd = ODY_FW_READ_REMOTE;
	i3c_fw_cfg.s.f_handle = file_handle;
	i3c_fw_cfg.s.dst = dest;
	i3c_fw_cfg.s.src = 0;

	/*
	 * Pass the size to xcp. If size is 0, xcp will return the size.
	 * But the download will fail.
	 */
	i3c_fw_cfg.s.size = size;

	i3c_fw_cfg.s.status = ODY_FW_READ_REQUEST;

	uint32_t *ptr = (uint32_t *)&i3c_fw_cfg;

	for (unsigned int i = 0; i < sizeof(ody_fw_rw_cfg_t) / 4; i++)
		mailbox->s.payload[i] = *ptr++;

	VERBOSE("Sending SCMI message xcp::%x ch_num::%x for firmware download::%p\n",
	xcpn, ODY_XCP_MBOX_DEV_E_AP_SECURE0, mailbox->s.payload);

	/* Write SCMI message doorbell AP secure to XCPN  */
	if (is_sec == SCMI_SEC_CH) {
		CSR_WRITE(ODY_XCPX_DEVX_XCP_MBOX(xcpn, ODY_XCP_MBOX_DEV_E_AP_SECURE0),
				1);
	} else {
		CSR_WRITE(ODY_XCPX_DEVX_XCP_MBOX(xcpn, ODY_XCP_MBOX_DEV_E_AP_NONSECURE0),
				1);
	}

	udelay(10000); // debug, prevent uart collision
	VERBOSE("Waiting for SCMI message ACK\n");

	int64_t timeout = (I3C_MAX_TIME_OUT_MICRO_SECS);

	scmi_chan_status_t status;

	status.u = mailbox->s.status.u;
	while (!status.s.channel_free) {
		if (!status_printed) {
			status_printed = 1;
			VERBOSE("I3C firmware download status at present::%lx\n",
				i3c_fw_cfg.s.status);
		}
		if (timeout <= 0) {
			WARN("Timeout waiting for SCMI message for response\n");
			return -1;
		}
		udelay(100);
		timeout -= 100;
		status.u = mailbox->s.status.u;
	}

	/* Check channel_status is free, no error, and reserved is zero */
	if (!status.s.channel_free || status.s.channel_error || status.s.rsvd_mbz) {
		WARN("SCMI channel status incorrect 0x%x\n", status.u);
		return -1;
	}
	/* Check response length, expect 8 byte status */
	if ((mailbox->s.length) != 16) {
		WARN("SCMI response length incorrect, %d instead of 8\n", mailbox->s.length);
		return -1;
	}

	VERBOSE("SCMI message complete\n");

	if ((mailbox->s.payload[1]) == ODY_FW_READ_COMPLETED) {
		VERBOSE("Firmware download successfully size::%x\n", mailbox->s.payload[2]);
		return mailbox->s.payload[2];
	}

	VERBOSE("I3C based firmware download failed status::%x\n", mailbox->s.payload[1]);
	return -1;
}

/**
 * Called to upload the firmware to remote
 * using I3C as the physical media and SCMI as
 * the application layer.
 *
 * @param xcpn - xcp core id
 * @param is_sec - secure or non secure
 * @param file_handle - file to be uploaded
 * @param src_ptr - file uploaded from  dest_ptr
 * @param size - size of file or raw data to be uploaded
 * @param is_blocking blocking or non blocking call
 *
 * @return file length uploaded on success, negative on failure
 */
int send_msg_to_xcp(int xcpn, int is_sec, int file_handle, uint64_t src,
						uint64_t size, uint8_t is_blocking)
{
	int32_t ch_addr = 0;
	uint8_t status_printed = 0;

	VERBOSE("in %s\n", __func__);

	/*  */
	VERBOSE("%s file handle::%d source::%lx call type blocking::%d\n",
			__func__, file_handle, src, is_blocking);

	ody_fw_rw_cfg_t i3c_fw_cfg;

	ch_addr = get_ch_addr(xcpn, is_sec);
	if (ch_addr < 0) {
		WARN("invalid channel address\n");
		return -1;
	}

	/* when uploading firmware from secure world like EBF, ATF use this address */
	volatile scmi_mailbox_t *mailbox = ((void *)(long)(ODY_CPC_RAM_MEMX(ch_addr / 8)));

	/* Package the I3C FW config as a payload to SCMI message  */
	VERBOSE("Building SCMI message for I3C firmware download config as payload\n");
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;       /* No flags */
	mailbox->s.length = sizeof(ody_fw_rw_cfg_t);

	scmi_header_t header;

	header.u = 0;
	header.s.token = 0; /* Unused */
	header.s.protocol_id = 0xb0; /* MRVL implementation defined */
	header.s.message_type = 0x00; /* Command message */
	header.s.message_id = SCMI_PROTO_MRVL_FW_DOWNLOAD; /* firmware download */
	mailbox->s.header.u = header.u;

	/* fill the i3c firmware config for download details*/
	i3c_fw_cfg.s.cmd = ODY_FW_WRITE_REMOTE;
	i3c_fw_cfg.s.f_handle = file_handle;
	i3c_fw_cfg.s.dst = 0;
	i3c_fw_cfg.s.src = src;
	i3c_fw_cfg.s.size = size;
	i3c_fw_cfg.s.status = ODY_FW_WRITE_REQUEST;

	uint32_t *ptr = (uint32_t *)&i3c_fw_cfg;

	for (unsigned int i = 0; i < sizeof(ody_fw_rw_cfg_t) / 4; i++)
		mailbox->s.payload[i] = *ptr++;

	VERBOSE("Sending SCMI message for firmware upload\n");

	/* Write SCMI message doorbell AP secure to XCPN  */
	if (is_sec == SCMI_SEC_CH) {
		CSR_WRITE(ODY_XCPX_DEVX_XCP_MBOX(xcpn, ODY_XCP_MBOX_DEV_E_AP_SECURE0),
				1);
	} else {
		CSR_WRITE(ODY_XCPX_DEVX_XCP_MBOX(xcpn, ODY_XCP_MBOX_DEV_E_AP_NONSECURE0),
				1);
	}

	if (is_blocking == I3C_UPLOAD_NON_BLOCKING_CALL) {
		VERBOSE("%s non blocking call, returns after posting to CCP\n",  __func__);
		return 0;
	}

	udelay(10000); // debug, prevent uart collision
	VERBOSE("Waiting for SCMI message ACK\n");

	int64_t timeout = (I3C_MAX_TIME_OUT_MICRO_SECS);

	if (ody_is_platform(PLATFORM_ASIM))
		timeout = 100;

	scmi_chan_status_t status;

	status.u = mailbox->s.status.u;
	while (!status.s.channel_free) {
		if (!status_printed) {
			status_printed = 1;
			VERBOSE("%s upload status at present::%lx\n",
					__func__,
					i3c_fw_cfg.s.status);
		}
		if (timeout <= 0) {
			WARN("Timeout waiting for SCMI message for response\n");
			return -1;
		}
		udelay(100);
		timeout -= 100;
		status.u = mailbox->s.status.u;
	}

	/* Check channel_status is free, no error, and reserved is zero */
	if (!status.s.channel_free || status.s.channel_error || status.s.rsvd_mbz) {
		WARN("SCMI channel status incorrect 0x%x\n", status.u);
		return -1;
	}
	/* Check response length, expect 8 byte status */
	if ((mailbox->s.length) != 16) {
		WARN("SCMI response length incorrect, %d instead of 8\n", mailbox->s.length);
		return -1;
	}

	VERBOSE("SCMI message complete\n");

	if ((mailbox->s.payload[1]) == ODY_FW_WRITE_COMPLETED) {
		VERBOSE("%s completed successfully size::%x\n",
				__func__,
				mailbox->s.payload[2]);
		return mailbox->s.payload[2];
	}

	VERBOSE("%s failed status::%x\n", __func__, mailbox->s.payload[1]);
	return -1;
}

/* Send message to MCP */
int send_mcp_scmi_message(int is_sec, int file_handle, uint64_t src, uint64_t size,
						uint8_t is_blocking)
{
	return send_msg_to_xcp(XCPN_MCP, is_sec, file_handle, src, size, is_blocking);
}

uint64_t scmi_get_real_time(void)
{
	int32_t ch_addr;
	int xcpn;

	volatile scmi_mailbox_t *mailbox;
	scmi_header_t header;
	int64_t timeout = (I3C_MAX_TIME_OUT_MICRO_SECS);
	uint64_t bmc_rt;
	scmi_chan_status_t status;
	uint8_t status_printed = 0;

	xcpn = XCPN_MCP;
	ch_addr = get_ch_addr(xcpn, SCMI_NSEC_CH);
	if (ch_addr < 0) {
		WARN("invalid channel address\n");
		return -1;
	}

	mailbox = ((void *)(long)(ODY_CPC_RAM_MEMX(ch_addr / 8)));
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	mailbox->s.length = sizeof(uint64_t);
	header.u = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_type = 0x00;
	header.s.message_id = SCMI_PROTO_MRVL_GET_TIME;
	mailbox->s.header.u = header.u;

	VERBOSE("Sending SCMI message for getting time\n");
	CSR_WRITE(ODY_XCPX_DEVX_XCP_MBOX(xcpn,
		ODY_XCP_MBOX_DEV_E_AP_NONSECURE0),
		1);

	status.u = mailbox->s.status.u;
	while (!status.s.channel_free) {
		if (!status_printed) {
			status_printed = 1;
			VERBOSE("%s upload status at present::%x\n",
					__func__,
					status.u);
		}
		if (timeout <= 0) {
			WARN("Timeout waiting for SCMI message for response\n");
			return -1;
		}

		timeout -= 1;
		status.u = mailbox->s.status.u;
	}

	/* Check channel_status is free, no error, and reserved is zero */
	if (!status.s.channel_free || status.s.channel_error || status.s.rsvd_mbz) {
		WARN("SCMI channel status incorrect 0x%x\n", status.u);
		return -1;
	}
	/* Check response length, expect 8 byte status */
	if ((mailbox->s.length) != 8) {
		WARN("SCMI response length incorrect, %d instead of 8\n", mailbox->s.length);
		return -1;
	}

	bmc_rt = mailbox->s.payload[1] | ((uint64_t) mailbox->s.payload[2] << 32);
	VERBOSE("%s completed successfully size::%lx\n",
				__func__, bmc_rt);
	return bmc_rt;
}
