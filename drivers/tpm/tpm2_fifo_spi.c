/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <errno.h>
#include <string.h>

#include <drivers/gpio_spi.h>
#include <drivers/tpm/tpm2.h>
#include <drivers/tpm/tpm2_chip.h>

#define ENCODE_LIMIT		128
#define CS_ASSERT_OFFSET	0xD4
#define RETRY_COUNT		50

extern struct spi_plat *spidev;

static int tpm2_spi_transfer(const void *data_out, void *data_in, uint8_t len)
{
	return spidev->ops->xfer(len, data_out, data_in);
}

/*
 * Reference: TCG PC Client Platform TPM Profile (PTP) Specification v1.05
 */
static int tpm2_spi_start_transaction(uint16_t tpm_reg, int access, uint8_t len)
{
	int rc;
	uint8_t header[4];
	uint8_t header_response[4];
	uint8_t zero = 0, byte;
	int retries;

	/* check to make sure len does not exceed the encoding limit */
	if (len > ENCODE_LIMIT) {
		return TPM_INVALID_PARAM;
	}

	/*
	 * 7.4.6 TPM SPI Bit protocol calls for the following header
	 * to be sent to the TPM at the start of every attempted read/write.
	 */

	/* header[0] contains the r/w and the xfer size, if the msb
	 * is set this is a read operation, if not set then a write.
	 * The size of the transfer is encoded, and must not overwrite
	 * the msb, therefore an ENCODE LIMIT of 128 is present.
	 */
	header[0] = ((access == TPM_READ) ? 0x80 : 0x00) | (len - 1);

	/*
	 * header[1] contains the address offset 0xD4_xxxx as defined
	 * in the TPM spec, since the CS# is asserted.
	 */
	header[1] = CS_ASSERT_OFFSET;

	/*
	 * header[2] and header[3] contain the address of the register
	 * to be read/written.
	 */
	header[2] = tpm_reg >> 8;
	header[3] = tpm_reg;

	rc = tpm2_spi_transfer(header, header_response, 4);
	if (rc != 0) {
		return TPM_ERR_TRANSFER;
	}

	/*
	 * 7.4.5 Flow Control defines a wait state in order to accomodate
	 * the TPM in case it needs to free its buffer.
	 */
	byte = header_response[3];
	if ((byte & 0x01) != 0U) {
		return TPM_SUCCESS;
	}

	/*
	 * if the wait state over bit is not set in the inital header_response,
	 * poll for the wait state over by sending a zeroed byte, if the
	 * RETRY_COUNT is exceeded the transfer fails.
	 */
	for (retries = RETRY_COUNT; retries > 0; retries--) {
		rc = tpm2_spi_transfer(&zero, &byte, 1);
		if (rc != 0) {
			return TPM_ERR_TRANSFER;
		}
		if ((byte & 0x01) != 0U) {
			return TPM_SUCCESS;
		}
	}

	if (retries == 0) {
		ERROR("%s: TPM Timeout\n", __func__);
		return TPM_ERR_TIMEOUT;
	}

	return TPM_SUCCESS;
}

static void tpm2_spi_end_transaction(void)
{
	spidev->ops->stop();
}

static void tpm2_spi_init(void)
{
	spidev->ops->get_access();
	spidev->ops->start();
}

static int tpm2_spi_read(uint16_t tpm_reg, void *in, uint8_t len)
{
	int rc;

	tpm2_spi_init();
	rc = tpm2_spi_start_transaction(tpm_reg, TPM_READ, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return rc;
	}

	rc = tpm2_spi_transfer(NULL, in, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return rc;
	}

	tpm2_spi_end_transaction();

	return TPM_SUCCESS;
}

static int tpm2_spi_write(uint16_t tpm_reg, const void *out, uint8_t len)
{
	int rc;

	tpm2_spi_init();

	rc = tpm2_spi_start_transaction(tpm_reg, TPM_WRITE, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return rc;
	}

	rc = tpm2_spi_transfer(out, NULL, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return rc;
	}

	tpm2_spi_end_transaction();

	return TPM_SUCCESS;
}

int tpm2_fifo_io(uint16_t tpm_reg, uint8_t rw, uint8_t len, void *val)
{
	int rc;

	if ((len != BYTE) && (len != WORD) && (len != DWORD)) {
		return TPM_INVALID_PARAM;
	}

	if (val == NULL) {
		return TPM_INVALID_PARAM;
	}

	if (rw == TPM_READ) {
		rc = tpm2_spi_read(tpm_reg, val, len);
	} else if (rw == TPM_WRITE) {
		rc = tpm2_spi_write(tpm_reg, val, len);
	} else {
		rc = TPM_INVALID_PARAM;
	}

	return rc;
}
