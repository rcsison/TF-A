/*
 * Copyright (c) 2023 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <utils.h>
#include <drivers/delay_timer.h>
#include <plat_ody.h>
#include <drivers/io/io_storage.h>
#include <assert.h>
#include <drivers/io/io_driver.h>
#include <arch/aarch64/arch_helpers.h>
#include <debug.h>
#include <plat_board_cfg.h>
#include <drivers/marvell/odyssey/ody_io_xcp.h>
#include <scmi_proto_mrvl.h>
#include <drivers/marvell/odyssey/scmi_tim_load.h>
#include <plat_mem_alloc.h>
#include "ody-arch.h"
#include "ody-csrs-cpc.h"
#include "ody-csrs-xcp.h"
#include "ody-csrs-rst.h"

#define MAX_NUM_TIMS		16	/** Max number of entries in list */
#define MAX_NUM_TIM_FILES	16	/** Maximum number of files loaded by TIM */

/***** Marvell Odyssey SCMI section *****/
#define CHANNEL_FREE	1
#define XCP_ID_SCP	ODY_CPC_XCP_MAP_E_SCP
#define XCP_ID_MCP	ODY_CPC_XCP_MAP_E_MCP
#define XCP_ID_CCP	ODY_CPC_XCP_MAP_E_CCP

#define XCP_FILE_XFER_ID XCP_ID_CCP

typedef union {
	uint32_t u;
	struct {
#if __BYTE_ORDER == __BIG_ENDIAN
		uint32_t rsvd_mbz : 30;     /* Must be zero */
		uint32_t channel_error : 1; /* Channel error? */
		uint32_t channel_free : 1;  /* Set if channel is free */
#else
		uint32_t channel_free : 1;  /* Set if channel is free */
		uint32_t channel_error : 1; /* Channel error? */
		uint32_t rsvd_mbz : 30;     /* Must be zero */
#endif
	} s;
} scmi_chan_status_t;

typedef union {
	uint32_t u;
	struct {
#if __BYTE_ORDER == __BIG_ENDIAN
		uint32_t reserved : 4;      /* Reserved by SCMI, must be zero */
		uint32_t token : 10;        /* SCMI Token */
		uint32_t protocol_id : 8;   /* SCMI Protocol ID */
		uint32_t message_type : 2;  /* SCMI Message Type */
		uint32_t message_id : 8;    /* SCMI Message ID */
#else
		uint32_t message_id : 8;    /* SCMI Message ID */
		uint32_t message_type : 2;  /* SCMI Message Type */
		uint32_t protocol_id : 8;   /* SCMI Protocol ID */
		uint32_t token : 10;        /* SCMI Token */
		uint32_t reserved : 4;      /* Reserved by SCMI, must be zero */
#endif
	} s;
} scmi_header_t;

typedef union {
	uint32_t u[16]; /* 7 word hdr and 9 words of payload. Can be resized */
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

static inline struct ody_xcp_dev_spec *spec_to_ody_xcp_spec(uintptr_t spec)
{
	const io_block_spec_t *__mptr = (io_block_spec_t *)spec;
	struct ody_xcp_dev_spec *dspec =
		(struct ody_xcp_dev_spec *)((char *)__mptr -
				offsetof(struct ody_xcp_dev_spec, spec));
	if (dspec->signature != ODY_XCP_SPEC_SIGNATURE) {
		ERROR("%s: Invalid signature 0x%lx, spec: 0x%lx\n",
		      __func__, dspec->signature, spec);
		return NULL;
	} else {
		return dspec;
	}
}

/**
 * Maps a XCP processor and security to SCMI channel number
 */
static int get_ch_addr(uint32_t xcpn, int is_sec)
{
	int ch_addr = 0;

	if ((xcpn == ODY_CPC_XCP_MAP_E_SCP) && (is_sec == SCMI_SEC_CH))
		ch_addr = SCMI_CH_SCP_SEC_ADDR;
	else if ((xcpn == ODY_CPC_XCP_MAP_E_SCP) && (is_sec == SCMI_NSEC_CH))
		ch_addr = SCMI_CH_SCP_NSEC_ADDR;
	else if ((xcpn == ODY_CPC_XCP_MAP_E_MCP) && (is_sec == SCMI_SEC_CH))
		ch_addr = SCMI_CH_MCP_SEC_ADDR;
	else if ((xcpn == ODY_CPC_XCP_MAP_E_MCP) && (is_sec == SCMI_NSEC_CH))
		ch_addr = SCMI_CH_MCP_NSEC_ADDR;
	else if ((xcpn == ODY_CPC_XCP_MAP_E_CCP) && (is_sec == SCMI_SEC_CH))
		ch_addr = SCMI_CH_CCP_SEC_ADDR;
	else if ((xcpn == ODY_CPC_XCP_MAP_E_CCP) && (is_sec == SCMI_NSEC_CH))
		ch_addr = SCMI_CH_CCP_NSEC_ADDR;
	else {
		ERROR("Invalid SCMI XCPN 0x%x or sec 0x%x\n", xcpn, is_sec);
		return -1;
	}
	return ch_addr;
}

/**
 * Copies a descriptor to the SCMI mailbox
 */
static void copy_desc_to_mb(volatile scmi_mailbox_t *mailbox,
			    void *src,
			    size_t size,
			    scmi_header_t header)
{
	unsigned int i;
	uint32_t *sptr = (uint32_t *)src;

	mailbox->s.header.u = ody_cpu_to_le32(header.u);
#if __BYTE_ORDER == __BIG_ENDIAN
	for (i = 0; i < size / 4; i += 2) {
		mailbox->s.payload[i + 1] = ody_cpu_to_le32(*sptr++);
		mailbox->s.payload[i] = ody_cpu_to_le32(*sptr++);
	}
#else
	for (i = 0; i < size / 4; i++) {
		mailbox->s.payload[i] = ody_cpu_to_le32(*sptr++);
	}
#endif
	mailbox->s.length = ody_cpu_to_le32(size + sizeof(scmi_header_t));
	WMB;
}

/**
 * Copies a descriptor from the SCMI mailbox
 */
static void copy_desc_from_mb(void *dest,
			      volatile scmi_mailbox_t *mailbox,
			      size_t size)
{
	unsigned int i;
	uint32_t *dptr = (uint32_t *)dest;

	RMB;
#if __BYTE_ORDER == __BIG_ENDIAN
	for (i = 0; i < size / 4; i += 2) {
		*dptr++ = ody_le32_to_cpu(mailbox->s.payload[i + 1]);
		*dptr++ = ody_le32_to_cpu(mailbox->s.payload[i]);
	}
#else
	for (i = 0; i < size / 4; i++) {
		*dptr++ = ody_le32_to_cpu(mailbox->s.payload[i]);
	}
#endif
}

static int send_scmi_msg(int xcpn, volatile scmi_mailbox_t *mailbox,
			 uint32_t timeout_ms, uint64_t *complete_code)
{
	scmi_chan_status_t status;
	uint64_t ccode;
	uint64_t timeout = timeout_ms * 1000;

	if (complete_code != NULL)
		*complete_code = -1ULL;

	if (ody_is_platform(PLATFORM_HW))
		mdelay(10);	/* Debug to prevent UART collision */

	/* Write SCMI message doorbell AP secure to XCPN  */
	CSR_WRITE(ODY_XCPX_DEVX_XCP_MBOX(xcpn, ODY_XCP_MBOX_DEV_E_AP_SECURE0), 1);
	mdelay(10);
	status.u = ody_le32_to_cpu(mailbox->s.status.u);
	while (!status.s.channel_free) {
		if (--timeout == 0) {
			ERROR("Timeout waiting for SCMI message\n");
			return -ETIMEDOUT;
		}
		udelay(1);
		status.u = ody_le32_to_cpu(mailbox->s.status.u);
	}

	if (!status.s.channel_free || status.s.channel_error || status.s.rsvd_mbz) {
		ERROR("SCMI channel status incorrect 0x%x\n", status.u);
		return -1;
	}
#if __BYTE_ORDER == __BIG_ENDIAN
	ccode = ody_cpu_to_le32(mailbox->s.payload[9]) |
			((uint64_t)ody_cpu_to_le32(mailbox->s.payload[8]) << 32);
#else
	ccode = ody_cpu_to_le32(mailbox->s.payload[8]) |
			((uint64_t)ody_cpu_to_le32(mailbox->s.payload[9]) << 32);
#endif
	if (complete_code != NULL)
		*complete_code = ccode;

	return 0;
}

static volatile scmi_mailbox_t *scmi_get_mbox(int channel)
{
	return (volatile scmi_mailbox_t *)ODY_CPC_RAM_MEMX(channel / 8);
}

/**
 * Start the SCMI TIM process and load the specified TIM
 */
static int i3c_open_tim(struct ody_xcp_dev_spec *dev_spec,
			const char *tim_name,
			bool override_boot,
			bool secondary)
{
	ody_firmware_tim_file_start_t i3c_fw_tim_start;
	ody_firmware_file_list_t *i3c_fw_file_list = NULL;
	ody_firmware_file_list_entry_t *i3c_fw_file_list_entry = NULL;
	volatile scmi_mailbox_t *mailbox;
	scmi_header_t header;
	int ch_addr;
	int status;
	uint64_t comp_code;
	int tim_index = -1;
	const char *name = dev_spec->tim_name;
	uint32_t i;
	int retry;

	if (dev_spec->state != ODY_XCP_S_IDLE) {
		ERROR("%s: Invalid state %d, expected IDLE\n", __func__, dev_spec->state);
		return -1;
	}
	ch_addr = get_ch_addr(XCP_FILE_XFER_ID, SCMI_SEC_CH);
	if (ch_addr < 0) {
		ERROR("%s: Cannot get channel address\n", __func__);
		return -EINVAL;
	}
	i3c_fw_file_list = odyssey_calloc(sizeof(*i3c_fw_file_list), 1);
	if (i3c_fw_file_list == NULL) {
		ERROR("%s: Out of memory\n", __func__);
		status = -ENOMEM;
		goto done;
	}

	mailbox = scmi_get_mbox(ch_addr);
	for (retry = 0; retry < 2; retry++) {
		mailbox->s.rsvd1_mbz = 0;
		mailbox->s.status.u = 0;
		mailbox->s.rsvd2_mbz = 0;
		mailbox->s.flags = 0;
		header.u = 0;
		header.s.token = 0;	/* Unused */
		header.s.protocol_id = 0xb0;	/* MRVL implemented defined */
		header.s.message_type = 0x00;	/* Command */
		header.s.message_id = SCMI_PROTO_MRVL_TIM_START;
		zeromem(&i3c_fw_tim_start, sizeof(i3c_fw_tim_start));
		i3c_fw_tim_start.s.cmd = 0;
		i3c_fw_tim_start.s.override_boot = override_boot;
		i3c_fw_tim_start.s.secondary_boot = secondary;

		copy_desc_to_mb(mailbox, &i3c_fw_tim_start, sizeof(i3c_fw_tim_start), header);
		status = send_scmi_msg(XCP_FILE_XFER_ID, mailbox, 2000, &comp_code);
		if (status != 0) {
			mailbox->s.rsvd1_mbz = 0;
			mailbox->s.status.u = 0;
			mailbox->s.rsvd2_mbz = 0;
			mailbox->s.flags = 0;
			header.u = 0;
			header.s.token = 0;
			header.s.protocol_id = 0xb0;
			header.s.message_type = 0x00;
			header.s.message_id = SCMI_PROTO_MRVL_TIM_ABORT;
			copy_desc_to_mb(mailbox, NULL, 0, header);
			status = send_scmi_msg(XCP_FILE_XFER_ID, mailbox, 2000, &comp_code);
			if (status != 0) {
				ERROR("Error aborting SCMI for TIM %s, comp code: 0x%lx\n",
				      name, comp_code);
				goto done;
			}
		} else {
			copy_desc_from_mb(&i3c_fw_tim_start, mailbox, sizeof(i3c_fw_tim_start));
		}
		if (status == 0)
			break;
	}
	i3c_fw_file_list->s.num_entries =  MAX_NUM_TIMS;
	i3c_fw_file_list->s.size = sizeof(*i3c_fw_file_list_entry) * MAX_NUM_TIMS;
	i3c_fw_file_list_entry = odyssey_calloc(sizeof(*i3c_fw_file_list_entry), MAX_NUM_TIMS);
	if (i3c_fw_file_list_entry == NULL) {
		ERROR("%s: Out of memory\n", __func__);
		status = -ENOMEM;
		goto done;
	}
	i3c_fw_file_list->s.dst = ody_cpu_to_le64((uint64_t)i3c_fw_file_list_entry);
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	header.u = 0;
	header.s.token = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_type = 0;
	header.s.message_id = SCMI_PROTO_MRVL_TIM_GET_TIM_LIST;
	copy_desc_to_mb(mailbox, i3c_fw_file_list, sizeof(*i3c_fw_file_list), header);
	status = send_scmi_msg(XCP_FILE_XFER_ID, mailbox, 2000, &comp_code);
	if (status != 0) {
		ERROR("Error getting SCMI TIM list for %s, comp code: 0x%lx\n",
		      name, comp_code);
		goto done;
	}
	copy_desc_from_mb(i3c_fw_file_list, mailbox, sizeof(i3c_fw_file_list));

	for (i = 0; i < i3c_fw_file_list->s.num_entries; i++) {
		if (!strncmp((char *)i3c_fw_file_list_entry[i].name, tim_name, 32))
			tim_index = i;
	}
	if (tim_index < 0) {
		ERROR("SCMI could not find TIM %s\n", tim_name);
		status = -1;
		goto done;
	}

	VERBOSE("Loading TIM %s\n", tim_name);
	i3c_fw_file_list->s.dst = ody_cpu_to_le64((uintptr_t)&i3c_fw_file_list_entry[tim_index]);
	i3c_fw_file_list->s.num_entries = 1;
	i3c_fw_file_list->s.size = sizeof(i3c_fw_file_list_entry[tim_index]);
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	header.u = 0;
	header.s.token = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_type = 0;
	header.s.message_id = SCMI_PROTO_MRVL_TIM_LOAD;
	copy_desc_to_mb(mailbox, i3c_fw_file_list, sizeof(*i3c_fw_file_list), header);
	status = send_scmi_msg(XCP_FILE_XFER_ID, mailbox, 2000, &comp_code);
	if (status != 0) {
		ERROR("Error loading TIM %s, comp code: 0x%lx\n", tim_name, comp_code);
		goto done;
	}
	copy_desc_from_mb(i3c_fw_file_list, mailbox, sizeof(i3c_fw_file_list));

done:
	if (status != 0) {
		if (i3c_fw_file_list != NULL) {
			odyssey_free(i3c_fw_file_list);
			i3c_fw_file_list = NULL;
		}
		if (i3c_fw_file_list_entry != NULL) {
			odyssey_free(i3c_fw_file_list_entry);
			i3c_fw_file_list_entry = NULL;
		}
		tim_index = -1;
	}
	memcpy(dev_spec->tim_name, tim_name, sizeof(dev_spec->tim_name));
	dev_spec->tim_file_list_entries = i3c_fw_file_list_entry;
	dev_spec->tim_list_entry_index = tim_index;
	dev_spec->tim_file_list = i3c_fw_file_list;
	dev_spec->xcp_id = XCP_FILE_XFER_ID;
	dev_spec->state = ODY_XCP_S_INIT;
	return status;
}

/**
 * Get list of file names stored in the TIM
 *
 * @param		dev_spec	Device specification
 * @param[in,out]	num_entries	Size of entries array input, number of actual entries output
 * @param[out]		entries		List of files stored
 */
int i3c_tim_get_tim_file_list(struct ody_xcp_dev_spec *dev_spec,
			      uint32_t *num_entries,
			      ody_firmware_file_list_entry_t *entries)
{
	ody_firmware_file_list_t i3c_file_list;
	volatile scmi_mailbox_t *mailbox;
	scmi_header_t header;
	int ch_addr;
	int status;
	int xcpn = dev_spec->xcp_id;
	uint64_t comp_code;

	if (dev_spec->state != ODY_XCP_S_INIT) {
		ERROR("%s: Invalid state %d, not in init state\n", __func__, dev_spec->state);
		return -1;
	}
	ch_addr = get_ch_addr(xcpn, SCMI_SEC_CH);
	if (ch_addr < 0)
		return -1;
	mailbox = scmi_get_mbox(ch_addr);
	zeromem(&i3c_file_list, sizeof(i3c_file_list));
	i3c_file_list.s.num_entries = *num_entries;
	i3c_file_list.s.size = sizeof(*entries) * *num_entries;
	i3c_file_list.s.dst = ody_cpu_to_le64((uint64_t)entries);
	VERBOSE("%s: entries ptr: %p\n", __func__, entries);
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	header.u = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_id = SCMI_PROTO_MRVL_GET_TIM_FILE_LIST;
	copy_desc_to_mb(mailbox, &i3c_file_list, sizeof(i3c_file_list), header);
	status = send_scmi_msg(xcpn, mailbox, 2000, &comp_code);
	if (status != 0) {
		ERROR("Error getting TIM file list, comp code: 0x%lx\n", comp_code);
		goto done;
	}
	copy_desc_from_mb(&i3c_file_list, mailbox, sizeof(i3c_file_list));
	*num_entries = i3c_file_list.s.num_entries;
done:
	return status;
}

/**
 * Loads the specified file from the currently loaded TIM
 *
 * @param	dev_spec	Device spec
 * @param	file_name	Name of file in TIM to load from file inventory
 * @param	load_address	Address to load file to
 * @param	max_size	Maximum size of file to read
 * @param[out]	bytes_read	Actual number of bytes read
 *
 * @return 0 for success, -1 on error
 */
int i3c_tim_load(struct ody_xcp_dev_spec *dev_spec,
		 const char *file_name,
		 uint64_t load_address,
		 size_t max_size,
		 size_t *bytes_read)
{

	ody_firmware_tim_download_file_t i3c_fw_download;
	ody_firmware_tim_download_file_entry_t *i3c_fw_download_entry = NULL;
	int32_t ch_addr;
	scmi_header_t header;
	int status;
	uint64_t comp_code;
	volatile scmi_mailbox_t *mailbox;
	int xcpn = dev_spec->xcp_id;

	if (dev_spec->state != ODY_XCP_S_INIT) {
		ERROR("%s: Invalid state %d, not in init state\n", __func__, dev_spec->state);
		return -1;
	}
	ch_addr = get_ch_addr(XCP_FILE_XFER_ID, SCMI_SEC_CH);
	if (ch_addr < 0)
		return -1;

	mailbox = scmi_get_mbox(ch_addr);
	i3c_fw_download_entry = (ody_firmware_tim_download_file_entry_t *)
		odyssey_calloc(sizeof(*i3c_fw_download_entry), 1);
	if (i3c_fw_download_entry == NULL) {
		ERROR("%s: Out of memory\n", __func__);
		status = -1;
		goto done;
	}

	i3c_fw_download_entry->s.name_length = strnlen(file_name, (TIM_FILENAME_MAX_LEN - 1));
	assert(i3c_fw_download_entry->s.name_length < TIM_FILENAME_MAX_LEN);
	memcpy(i3c_fw_download_entry->s.name, file_name,
	       i3c_fw_download_entry->s.name_length);
	i3c_fw_download_entry->s.name[i3c_fw_download_entry->s.name_length] = '\0';
	i3c_fw_download_entry->s.dst = load_address;
	i3c_fw_download_entry->s.size = max_size;
	i3c_fw_download_entry->s.address_secure = dev_spec->file_address_secure;

	zeromem(&i3c_fw_download, sizeof(i3c_fw_download));
	i3c_fw_download.s.use_descriptors = 1;
	i3c_fw_download.s.num_files = 1;
	i3c_fw_download.s.desc_addr =
		ody_cpu_to_le64((uint64_t)i3c_fw_download_entry);
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	header.u = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_id = SCMI_PROTO_MRVL_TIM_DOWNLOAD_FILE;
	copy_desc_to_mb(mailbox, &i3c_fw_download, sizeof(i3c_fw_download), header);
	status = send_scmi_msg(xcpn, mailbox,
			       max_size * 10000,
			       &comp_code);

	if (status != 0) {
		ERROR("Could not load %s from TIM %s, comp code: 0x%lx\n",
		      file_name, dev_spec->tim_name, comp_code);
		goto done;
	}
	copy_desc_from_mb(&i3c_fw_download, mailbox, sizeof(i3c_fw_download));
	if (i3c_fw_download.s.status != 0) {
		status = -1;
		ERROR("Error reading %s from TIM %s, status: 0x%lx\n",
		      file_name, dev_spec->tim_name,
		      i3c_fw_download.s.status);
		goto done;
	}
	*bytes_read = i3c_fw_download_entry->s.size;
done:
	if (i3c_fw_download_entry) {
		odyssey_free(i3c_fw_download_entry);
	}
	if (status == 0)
		dev_spec->state = ODY_XCP_S_LOADED;
	return status;
}

/**
 * Call this when done processing TIMs
 */
int i3c_tim_done(struct ody_xcp_dev_spec *dev_spec)
{
	int32_t ch_addr;
	scmi_header_t header;
	int status;
	uint64_t comp_code;
	volatile scmi_mailbox_t *mailbox;
	int xcpn = dev_spec->xcp_id;

	ch_addr = get_ch_addr(XCP_FILE_XFER_ID, SCMI_SEC_CH);
	if (ch_addr < 0)
		return -1;

	mailbox = scmi_get_mbox(ch_addr);
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	header.u = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_id = SCMI_PROTO_MRVL_TIM_DONE;
	copy_desc_to_mb(mailbox, NULL, 0, header);
	status = send_scmi_msg(xcpn, mailbox, 2000, &comp_code);
	if (status == 0) {
		dev_spec->state = ODY_XCP_S_IDLE;
	} else {
		dev_spec->state = ODY_XCP_S_ERROR;
		ERROR("%s: Error shutting down SCMI TIM LOAD support, comp code: 0x%lx\n",
		      __func__, comp_code);
	}
	if (dev_spec->tim_file_list) {
		odyssey_free(dev_spec->tim_file_list);
		dev_spec->tim_file_list = NULL;
	}
	if (dev_spec->tim_file_list_entries) {
		odyssey_free(dev_spec->tim_file_list_entries);
		dev_spec->tim_file_list_entries = NULL;
	}
	dev_spec->tim_list_entry_index = -1;

	return status;
}

int i3c_tim_abort(struct ody_xcp_dev_spec *dev_spec)
{
	int32_t ch_addr;
	scmi_header_t header;
	int status;
	uint64_t comp_code;
	volatile scmi_mailbox_t *mailbox;
	int xcpn = dev_spec->xcp_id;

	ch_addr = get_ch_addr(XCP_FILE_XFER_ID, SCMI_SEC_CH);
	if (ch_addr < 0)
		return -1;

	mailbox = scmi_get_mbox(ch_addr);
	mailbox->s.rsvd1_mbz = 0;
	mailbox->s.status.u = 0;
	mailbox->s.rsvd2_mbz = 0;
	mailbox->s.flags = 0;
	header.u = 0;
	header.s.protocol_id = 0xb0;
	header.s.message_id = SCMI_PROTO_MRVL_TIM_ABORT;
	copy_desc_to_mb(mailbox, NULL, 0, header);
	status = send_scmi_msg(xcpn, mailbox, 2000, &comp_code);
	if (status == 0) {
		dev_spec->state = ODY_XCP_S_IDLE;
	} else {
		dev_spec->state = ODY_XCP_S_ERROR;
		ERROR("%s: Error shutting down SCMI TIM LOAD support, comp code: 0x%lx\n",
		      __func__, comp_code);
	}
	if (dev_spec->tim_file_list) {
		odyssey_free(dev_spec->tim_file_list);
		dev_spec->tim_file_list = NULL;
	}
	if (dev_spec->tim_file_list_entries) {
		odyssey_free(dev_spec->tim_file_list_entries);
		dev_spec->tim_file_list_entries = NULL;
	}
	dev_spec->tim_list_entry_index = -1;

	return status;

}

/***** Driver portion *****/
static io_type_t xcp_dev_type(void);
static int xcp_dev_open(const uintptr_t dev_spec, io_dev_info_t **dev_info);
static int xcp_dev_init(io_dev_info_t *dev_info, const uintptr_t init_params);
static int xcp_dev_close(io_dev_info_t *dev_info);
static int xcp_file_open(io_dev_info_t *dev_info, const uintptr_t spec, io_entity_t *entity);
static int xcp_file_len(io_entity_t *entity, size_t *length);
static int xcp_file_read(io_entity_t *entity, uintptr_t buffer, size_t length, size_t *length_read);
static int xcp_file_close(io_entity_t *entity);

static const struct io_dev_funcs xcp_dev_funcs = {
	.type = xcp_dev_type,
	.open = xcp_file_open,
	.seek = NULL,
	.size = xcp_file_len,
	.read = xcp_file_read,
	.write = NULL,
	.close = xcp_file_close,
	.dev_init = xcp_dev_init,
	.dev_close = xcp_dev_close,
};

static struct ody_xcp_dev_params xcp_dev_parameters;
static io_dev_info_t xcp_dev_info = {
	.funcs = &xcp_dev_funcs,
	.info = (uintptr_t)NULL,
};

static io_type_t xcp_dev_type(void)
{
	return IO_TYPE_MARVELL_ODY_XCP;
}

static int xcp_dev_open(const uintptr_t dev_spec, io_dev_info_t **dev_info)
{
	struct ody_xcp_dev_spec *dspec = spec_to_ody_xcp_spec(dev_spec);

	if ((void *)dspec == NULL) {
		ERROR("%s: dev_spec is NULL\n", __func__);
		ERROR("%s: Caller: %p\n", __func__,
		      __builtin_return_address(0));
		console_flush();
		panic();

	}
	assert(dspec != NULL);

	xcp_dev_info.funcs = &xcp_dev_funcs;
	xcp_dev_info.info = (uintptr_t)dspec;
	*dev_info = &xcp_dev_info;

	return 0;
}

static int xcp_dev_init(io_dev_info_t *dev_info, const uintptr_t init_params)
{
	struct ody_xcp_dev_params *dev_params =
		(struct ody_xcp_dev_params *)init_params;

	assert(dev_info != NULL);
	xcp_dev_parameters.override_boot = dev_params->override_boot;
	xcp_dev_parameters.use_secondary = dev_params->use_secondary;
	strlcpy(xcp_dev_parameters.tim_name, dev_params->tim_name,
		sizeof(xcp_dev_parameters.tim_name));
	strlcpy(xcp_dev_parameters.file_name, dev_params->file_name,
		sizeof(xcp_dev_parameters.file_name));

	return 0;
}

static int xcp_dev_close(io_dev_info_t *dev_info)
{
	return i3c_tim_done((struct ody_xcp_dev_spec *)dev_info->info);
}

static int xcp_file_open(io_dev_info_t *dev_info, const uintptr_t spec, io_entity_t *entity)
{
	struct ody_xcp_dev_spec *spec_ptr = (struct ody_xcp_dev_spec *)spec;
	int status;
	uint32_t num_files = MAX_NUM_TIM_FILES;	/* Maximum number of files */
	ody_firmware_file_list_entry_t *entries = NULL;
	int i;

	assert(spec != (uintptr_t)NULL);
	console_flush();
	status = i3c_open_tim(spec_ptr,
			      spec_ptr->tim_name,
			      spec_ptr->override_boot,
			      spec_ptr->secondary_boot);
	if (status != 0)
		goto done;
	entries = odyssey_calloc(sizeof(ody_firmware_file_list_entry_t), MAX_NUM_TIMS);
	if (entries == NULL) {
		status = -ENOMEM;
		goto done;
	}

	console_flush();
	status = i3c_tim_get_tim_file_list(spec_ptr,
					   &num_files,
					   entries);
	if (status != 0) {
		ERROR("Error %d getting file list from TIM with %u files\n",
		      status, num_files);
		goto done;
	}
	VERBOSE("TIM contains %u files\n", num_files);
	console_flush();
	if (num_files > MAX_NUM_TIM_FILES)
		num_files = MAX_NUM_TIM_FILES;
	for (i = 0; i < num_files; i++) {
		console_flush();
		if (!strncmp((char *)entries[i].name, spec_ptr->file_name, 32)) {
			spec_ptr->file_size = entries[i].size;
			break;
		}
	}

	if (i == num_files) {
		ERROR("Could not find file %.32s in TIM %.32s, count: %u\n",
		      spec_ptr->file_name, spec_ptr->tim_name, i);
		status = -ENOENT;
		goto done;
	}
	spec_ptr->file_size = entries[i].size;
	entity->info = (uintptr_t)spec_ptr;
done:
	if (status != 0 && entries != NULL)
		odyssey_free(entries);
	return status;
}

static int xcp_file_len(io_entity_t *entity, size_t *length)
{
	struct ody_xcp_dev_spec *spec_ptr = (struct ody_xcp_dev_spec *)entity->info;

	*length = spec_ptr->file_size;
	return 0;
}

static int xcp_file_read(io_entity_t *entity, uintptr_t buffer, size_t length, size_t *length_read)
{
	struct ody_xcp_dev_spec *dev_spec = (struct ody_xcp_dev_spec *)entity->info;
	int status;

	status = i3c_tim_load(dev_spec, dev_spec->file_name, buffer, length, length_read);
	return status;
}

static int xcp_file_close(io_entity_t *entity)
{
	return 0;
}

static const io_dev_connector_t xcp_dev_connector = {
	.dev_open = xcp_dev_open,
};

int register_io_dev_xcp(const io_dev_connector_t **dev_con)
{
	int result;

	assert(dev_con != NULL);
	result = io_register_device(&xcp_dev_info);
	if (result == 0)
		*dev_con = &xcp_dev_connector;
	return result;
}
