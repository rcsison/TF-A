/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <errno.h>
#include <string.h>

#include <drivers/gpio.h>
#include <drivers/spi.h>
#include <drivers/tpm/tpm2.h>
#include <drivers/tpm/tpm2_chip.h>

#define ENCODE_LIMIT		128
#define CS_ASSERT_OFFSET	0xD4
#define RETRY_COUNT			50

extern struct spi_plat *spidev;

static int tpm2_spi_transfer(const uint8_t *data_out, uint8_t *data_in, uint16_t len)
{
	return spidev->ops->xfer(len, data_out, data_in);
}

static int tpm2_spi_start_transaction(uint32_t addr, int access, uint16_t len)
{
	int rc;
	uint8_t header[4];
	uint8_t header_response[4];
	uint8_t zero = 0, byte;
	int retries;

	/* check to make sure len does not exceed the encoding limit */
	if(len > ENCODE_LIMIT) {
		return -1;
	}

	/* TPM SPI Bit protocol calls for the following header to be
	 * sent to the TPM at the start of every attempted read/write.
	 */

	/* header[0] contains the r/w and the xfer size, if the msb
	 * is set this is a read operation, if not set then a write.
	 * The size of the transfer is encoded, and must not overwrite
	 * the msb, therefore an ENCODE LIMIT of 128 is present.
	 */
	header[0] = ((access == TPM_READ) ? 0x80 : 0x00) | (len - 1);

	/* header[1] contains the offset 0xD4_xxxx as defined in the
	 * TPM spec, since the CS# is asserted.
	 */
	header[1] = CS_ASSERT_OFFSET;

	/* header[2] and header[3] contain the address of the register
	 * to be read/written.
	 */
	header[2] = addr >> 8;
	header[3] = addr;

	rc = tpm2_spi_transfer(header, header_response, 4);
	if(rc != 0) {
		return -1;
	}

	/* wait for the Ready bit (lsb) before continuing */
	byte = header_response[3];
	if ((byte & 0x01) != 0U) {
		return 0;
	}

	for (retries = RETRY_COUNT; retries > 0; retries--) {
		rc = tpm2_spi_transfer(&zero, &byte, 1);
		if (rc != 0) {
			return -1;
		}
		if ((byte & 0x01) != 0U) {
			return 0;
		}
	}

	if(retries == 0) {
		ERROR("TPM : Timeout\n");
		return -1;
	}

	return 0;
}

static void tpm2_spi_end_transaction()
{
	spidev->ops->stop();
}

static void tpm2_spi_init()
{
	spidev->ops->get_access();
	spidev->ops->start();
}

static int tpm2_spi_read(uint32_t addr, uint8_t *in, uint16_t len)
{
	int rc;

	tpm2_spi_init();
	rc = tpm2_spi_start_transaction(addr, TPM_READ, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return -1;
	}

	rc = tpm2_spi_transfer(NULL, in, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return -1;
	}

	tpm2_spi_end_transaction();

	return 0;
}

static int tpm2_spi_write(uint32_t addr, const uint8_t *out, uint16_t len)
{
	int rc;

	tpm2_spi_init();

	rc = tpm2_spi_start_transaction(addr, TPM_WRITE, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return -1;
	}

	rc = tpm2_spi_transfer(out, NULL, len);
	if (rc != 0) {
		tpm2_spi_end_transaction();
		return -1;
	}

	tpm2_spi_end_transaction();

	return 0;
}

int tpm2_fifo_io(uintptr_t addr, uint8_t rw, uint8_t len, uint8_t val)
{
	uint32_t result = 0;
	int ret = 0;

	if ((len != BYTE) && (len != WORD) && (len != DWORD)) {
		return -1;
	}

	if(rw == TPM_READ) {
		ret = tpm2_spi_read((uint32_t)addr, (uint8_t*)&result, len);
		if(ret != 0) {
			return ret;
		}
		return result;
	} else if(rw == TPM_WRITE) {
		ret = tpm2_spi_write((uint32_t)addr, &val , len);
	} else {
		ret = -1;
	}

	return ret;
}
