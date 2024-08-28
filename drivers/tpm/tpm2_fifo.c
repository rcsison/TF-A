/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <drivers/delay_timer.h>
#include <drivers/tpm/tpm2.h>
#include <drivers/tpm/tpm2_chip.h>
#include <drivers/tpm/tpm2_interface.h>

#define LOCALITY_START_ADDRESS(x, y) \
	((uint16_t)(x->address + (0x1000 * y)))

static int tpm2_get_info(struct tpm_chip_data *chip_data, uint8_t locality)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, locality);
	uint32_t vid_did;
	uint8_t revision;
	int err;

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_VENDID,
				TPM_READ, DWORD, &vid_did);
	if (err < 0) {
		return err;
	}

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_REVID,
				TPM_READ, BYTE, &revision);
	if (err < 0) {
		return err;
	}

	INFO("TPM Chip: vendor-id 0x%x, device-id 0x%x, revision-id: 0x%x\n",
		0xFFFF & vid_did, vid_did >> 16, revision);

	return TPM_SUCCESS;
}

static int tpm2_wait_reg_bits(uint16_t reg, uint8_t set, unsigned long timeout, uint8_t *status)
{
	int err;
	uint64_t timeout_delay = timeout_init_us(timeout * 1000);

	do {
		err = tpm2_fifo_io(reg, TPM_READ, BYTE, status);
		if (err < 0) {
			return err;
		}
		if ((*status & set) == set) {
			return TPM_SUCCESS;
		}
	} while (!timeout_elapsed(timeout_delay));

	return TPM_ERR_TIMEOUT;
}

static int tpm2_fifo_request_access(struct tpm_chip_data *chip_data, uint8_t locality)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, locality);
	uint8_t status, write_val;
	int err;

	write_val = TPM_ACCESS_REQUEST_USE;

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_ACCESS,
			TPM_WRITE, BYTE, &write_val);
	if (err < 0) {
		return err;
	}

	err = tpm2_wait_reg_bits(tpm_base_addr + TPM_FIFO_REG_ACCESS,
					TPM_ACCESS_ACTIVE_LOCALITY,
					chip_data->timeout_msec_a, &status);
	if (err == 0) {
		chip_data->locality = locality;
		return TPM_SUCCESS;
	}

	return err;
}

static int tpm2_fifo_release_locality(struct tpm_chip_data *chip_data, uint8_t locality)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, locality);
	uint8_t buf, write_val;
	int err;

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_ACCESS,
			TPM_READ, BYTE, &buf);
	if (err < 0) {
		return err;
	}

	write_val = TPM_ACCESS_RELINQUISH_LOCALITY;

	if (buf & (TPM_ACCESS_REQUEST_PENDING | TPM_ACCESS_VALID)) {
		return tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_ACCESS,
				TPM_WRITE, BYTE, &write_val);
	}

	ERROR("%s: Unable to release locality\n", __func__);
	return TPM_ERR_RESPONSE;
}

static int tpm2_fifo_prepare(struct tpm_chip_data *chip_data)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, chip_data->locality);
	uint8_t status, write_val;
	int err;

	write_val = TPM_STAT_COMMAND_READY;

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_STATUS,
			TPM_WRITE, BYTE, &write_val);
	if (err < 0) {
		return err;
	}

	err = tpm2_wait_reg_bits(tpm_base_addr + TPM_FIFO_REG_STATUS,
				TPM_STAT_COMMAND_READY,
				chip_data->timeout_msec_b, &status);
	if (err < 0) {
		ERROR("%s: TPM Status Busy\n", __func__);
		return err;
	}

	return TPM_SUCCESS;
}

static int tpm2_fifo_read_burstcount(struct tpm_chip_data *chip_data, uint16_t *burstcount)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, chip_data->locality);
	uint64_t timeout_delay = timeout_init_us(chip_data->timeout_msec_a * 1000);
	int err;

	if (burstcount == NULL) {
		return TPM_INVALID_PARAM;
	}

	do {
		uint8_t byte0, byte1;

		err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_BURST_COUNT,
				TPM_READ, BYTE, &byte0);
		if (err < 0) {
			return err;
		}

		err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_BURST_COUNT + 1,
				TPM_READ, BYTE, &byte1);
		if (err < 0) {
			return err;
		}

		*burstcount = (uint16_t)((byte1 << 8) + byte0);
		if (*burstcount != 0U) {
			return TPM_SUCCESS;
		}
	} while (!timeout_elapsed(timeout_delay));

	return TPM_ERR_TIMEOUT;
}

static int tpm2_fifo_send(struct tpm_chip_data *chip_data, const tpm_cmd *buf)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, chip_data->locality);
	uint8_t status, write_val;
	uint16_t burstcnt;
	int err;
	uint32_t len, index;

	if (sizeof(buf->header) != TPM_HEADER_SIZE) {
		ERROR("%s: invalid command header size.\n", __func__);
		return TPM_INVALID_PARAM;
	}

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_STATUS,
			TPM_READ, BYTE, &status);
	if (err < 0) {
		return err;
	}

	if (!(status & TPM_STAT_COMMAND_READY)) {
		err = tpm2_fifo_prepare(chip_data);
		if (err < 0) {
			return err;
		}
	}

	/* write the command header to the TPM first */
	const uint8_t *header_data = (const uint8_t *)&buf->header;

	for (index = 0; index < TPM_HEADER_SIZE; index++) {
		err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_DATA_FIFO,
				TPM_WRITE, BYTE, (void *)&header_data[index]);
		if(err < 0) {
			return err;
		}
	}

	len =  bswap32(buf->header.cmd_size);

	while (index < len) {
		err = tpm2_fifo_read_burstcount(chip_data, &burstcnt);
		if (err < 0) {
			return err;
		}

		for (; burstcnt > 0U && index < len; burstcnt--) {
			err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_DATA_FIFO,
					TPM_WRITE,
				       	BYTE,
				       	(void *)&buf->data[index - TPM_HEADER_SIZE]);
			if (err < 0) {
				return err;
			}
			index++;
		}
	}

	err = tpm2_wait_reg_bits(tpm_base_addr + TPM_FIFO_REG_STATUS,
				TPM_STAT_VALID,
				chip_data->timeout_msec_c,
				&status);
	if (err < 0) {
		return err;
	}

	if (status & TPM_STAT_EXPECT) {
		ERROR("%s: TPM is still expecting data after command buffer is sent\n", __func__);
		return TPM_ERR_TRANSFER;
	}

	write_val = TPM_STAT_GO;

	err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_STATUS,
			TPM_WRITE, BYTE, &write_val);
	if (err < 0) {
		return err;
	}

	return TPM_SUCCESS;
}

static int tpm2_fifo_receive(struct tpm_chip_data *chip_data, tpm_cmd *buf)
{
	uint16_t tpm_base_addr = LOCALITY_START_ADDRESS(chip_data, chip_data->locality);
	int size = 0, bytes_expected, err;
	uint8_t status;
	uint16_t burstcnt;

	if (sizeof(buf->header) != TPM_HEADER_SIZE) {
		ERROR("%s: invalid command header size.\n", __func__);
		return TPM_INVALID_PARAM;
	}

	err = tpm2_wait_reg_bits(tpm_base_addr + TPM_FIFO_REG_STATUS,
				TPM_STAT_AVAIL,
				chip_data->timeout_msec_c,
				&status);
	if (err < 0) {
		return err;
	}

	/* read the response header from the TPM first */
	uint8_t *header_data = (uint8_t *)&buf->header;

	while (size < TPM_HEADER_SIZE) {
		err = tpm2_fifo_read_burstcount(chip_data, &burstcnt);
		if (err < 0) {
			ERROR("%s: TPM burst count error\n", __func__);
			return err;
		}

		for (; burstcnt > 0U && size < TPM_HEADER_SIZE; burstcnt--, size++) {
			err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_DATA_FIFO,
					TPM_READ,
				       	BYTE,
				       	(void *)&header_data[size]);
			if (err < 0) {
				return err;
			}
		}
	}

	bytes_expected = bswap32(buf->header.cmd_size);
	if (bytes_expected > sizeof(*buf)) {
		ERROR("%s: tpm response buffer cannot store expected response\n", __func__);
		return TPM_INVALID_PARAM;
	}

	if (size == bytes_expected) {
		return size;
	}

	err = tpm2_wait_reg_bits(tpm_base_addr + TPM_FIFO_REG_STATUS,
				TPM_STAT_AVAIL,
				chip_data->timeout_msec_c,
				&status);
	if (err < 0) {
		return err;
	}

	while (size < bytes_expected) {
		err = tpm2_fifo_read_burstcount(chip_data, &burstcnt);
		if (err < 0) {
			ERROR("%s: TPM burst count error\n", __func__);
			return err;
		}

		for (; burstcnt > 0U && size < bytes_expected; burstcnt--, size++) {
			err = tpm2_fifo_io(tpm_base_addr + TPM_FIFO_REG_DATA_FIFO,
					TPM_READ,
				       	BYTE,
				       	(void *)&buf->data[size - TPM_HEADER_SIZE]);
			if (err < 0) {
				return err;
			}
		}
	}

	if (size < bytes_expected) {
		ERROR("%s: response buffer size is less than expected\n", __func__);
		return TPM_ERR_RESPONSE;
	}

	return TPM_SUCCESS;
}

static interface_ops_t fifo_ops = {
	.get_info = tpm2_get_info,
	.send = tpm2_fifo_send,
	.receive = tpm2_fifo_receive,
	.request_access = tpm2_fifo_request_access,
	.release_locality = tpm2_fifo_release_locality,
};

struct interface_ops *
tpm_interface_getops(struct tpm_chip_data *chip_data,  uint8_t locality)
{
	return &fifo_ops;
}
