/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <drivers/delay_timer.h>
#include <drivers/tpm/tpm2.h>
#include <drivers/tpm/tpm2_chip.h>
#include <drivers/tpm/tpm2_interface.h>

#define CMD_SIZE_OFFSET	6

#define SINGLE_BYTE	1
#define TWO_BYTES	2
#define FOUR_BYTES	4

struct interface_ops *interface;

static int tpm_xfer(chip_data_t *chip_data, const uint8_t *send, uint8_t *receive)
{
	int ret;

	ret = interface->send(chip_data, (uint8_t *) send);
	if (ret < 0) {
		return ret;
	}

	ret = interface->receive(chip_data, receive, MAX_SIZE_CMDBUF);
	if (ret < 0) {
		return ret;
	}

	return ret;
}

int tpm_interface_init(chip_data_t *chip_data, uint8_t locality)
{
	int err;

	interface = tpm_interface_getops(chip_data, locality);

	err = interface->request_access(chip_data, locality);
	if (err != 0) {
		return err;
	}

	err = interface->get_info(chip_data, locality);
	if (err != 0) {
		return err;
	}

	return 0;
}

int tpm_interface_close(chip_data_t *chip_data, uint8_t locality)
{
	return interface->release_locality(chip_data, locality);
}

static int tpm_update_buffer(tpm_cmd *buf, uint32_t new_data, size_t new_len)
{
	int i, j, command_size, start;

	command_size = bswap32(buf->header.cmd_size);

	if (command_size + new_len > MAX_SIZE_CMDBUF) {
		ERROR("%s: illegal attempt to write to buffer, avoiding overflow\n", __func__);
		return -1;
	}
	/* Take the current command size and subtract the cmd header size
	 * so that that data buffer is written to starting at index 0.
	 */
	start = command_size - TPM_HEADER_SIZE;

	if (new_len == SINGLE_BYTE) {
		/* do not reverse byte order */
	} else if (new_len == TWO_BYTES) {
		new_data = bswap16(new_data & 0xFFFF);
	} else if (new_len == FOUR_BYTES) {
		new_data = bswap32(new_data);
	} else {
		ERROR("%s: Invalid data length\n", __func__);
		return -1;
	}

	uint8_t *ptr = (uint8_t *)&new_data;

	for (i = start, j = 0; i < start + new_len; i++, j++) {
		buf->data[i] = ptr[j];
	}
	buf->header.cmd_size = bswap32(command_size + new_len);

	return 0;
}


int tpm_startup(chip_data_t *chip_data, uint16_t mode)
{
	tpm_cmd startup_cmd;
	uint8_t response_buffer[MAX_SIZE_CMDBUF];
	uint32_t tpm_rc;
	int ret;

	memset(&startup_cmd, 0, sizeof(startup_cmd));

	startup_cmd.header.tag = bswap16(TPM_ST_NO_SESSIONS);
	startup_cmd.header.cmd_size = bswap32(sizeof(tpm_cmd_hdr));
	startup_cmd.header.cmd_code = bswap32(TPM_CMD_STARTUP);

	ret = tpm_update_buffer(&startup_cmd, mode, sizeof(mode));
	if (ret < 0) {
		return ret;
	}

	ret = tpm_xfer(chip_data,
			(uint8_t *) &startup_cmd,
			(void *)&response_buffer);
	if (ret < 0) {
		return ret;
	}

	tpm_rc = bswap32(*(uint32_t *)&response_buffer[CMD_SIZE_OFFSET]);
	if (tpm_rc != TPM_SUCCESS) {
		ERROR("%s: response code contains error = %X\n", __func__, tpm_rc);
		return -1;
	}

	return 0;
}

int tpm_pcr_extend(chip_data_t *chip_data, uint32_t index,
		uint16_t algorithm, const uint8_t *digest,
		uint32_t digest_len)
{
	tpm_cmd pcr_extend_cmd;
	uint8_t response_buffer[MAX_SIZE_CMDBUF];
	uint32_t tpm_rc;
	int ret;

	memset(&pcr_extend_cmd, 0, sizeof(pcr_extend_cmd));

	if (digest == NULL) {
		return -1;
	}
	pcr_extend_cmd.header.tag = bswap16(TPM_ST_SESSIONS);
	pcr_extend_cmd.header.cmd_size = bswap32(sizeof(tpm_cmd_hdr));
	pcr_extend_cmd.header.cmd_code = bswap32(TPM_CMD_PCR_EXTEND);

	/* handle (PCR Index)*/
	ret = tpm_update_buffer(&pcr_extend_cmd, index, sizeof(index));
	if (ret < 0) {
		return ret;
	}

	/* authorization size , session handle, nonce size, attributes*/
	ret = tpm_update_buffer(&pcr_extend_cmd, TPM_MIN_AUTH_SIZE, sizeof(uint32_t));
	if (ret < 0) {
		return ret;
	}
	ret = tpm_update_buffer(&pcr_extend_cmd, TPM_RS_PW, sizeof(uint32_t));
	if (ret < 0) {
		return ret;
	}
	ret = tpm_update_buffer(&pcr_extend_cmd, TPM_ZERO_NONCE_SIZE, sizeof(uint16_t));
	if (ret < 0) {
		return ret;
	}
	ret = tpm_update_buffer(&pcr_extend_cmd, TPM_ATTRIBUTES_DISABLE, sizeof(uint8_t));
	if (ret < 0) {
		return ret;
	}

	/* hmac/password size */
	ret = tpm_update_buffer(&pcr_extend_cmd, TPM_ZERO_HMAC_SIZE, sizeof(uint16_t));
	if (ret < 0) {
		return ret;
	}

	/* hashes count */
	ret = tpm_update_buffer(&pcr_extend_cmd, TPM_SINGLE_HASH_COUNT, sizeof(uint32_t));
	if (ret < 0) {
		return ret;
	}

	/* hash algorithm */
	ret = tpm_update_buffer(&pcr_extend_cmd, algorithm, sizeof(algorithm));
	if (ret < 0) {
		return ret;
	}

	/* digest */
	for (int i = 0; i < digest_len; i++) {
		ret = tpm_update_buffer(&pcr_extend_cmd, digest[i], sizeof(uint8_t));
		if (ret < 0) {
			return ret;
		}
	}

	ret = tpm_xfer(chip_data,
			(uint8_t *) &pcr_extend_cmd,
			(void *)&response_buffer);
	if (ret < 0) {
		return ret;
	}

	tpm_rc = bswap32(*(uint32_t *)&response_buffer[CMD_SIZE_OFFSET]);
	if (tpm_rc != TPM_SUCCESS) {
		ERROR("%s: response code contains error = %X\n", __func__, tpm_rc);
		return -1;
	}

	return 0;
}
