/*
 * Copyright (c) 2024, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <stdlib.h>

#include <common/debug.h>
#include <drivers/tpm/tpm2_chip.h>
#include <drivers/gpio.h>
#include <platform_def.h>

static struct spi_plat gpio_spidev;

int gpio_spi_miso(void)
{
	return gpio_get_value(gpio_spidev.miso);
}

static void gpio_spi_scl(int bit)
{
	gpio_set_value(gpio_spidev.sclk, bit);
}

static void gpio_spi_sda(int bit)
{
	gpio_set_value(gpio_spidev.mosi, bit);
}

static void gpio_spi_start(void)
{
	gpio_set_value(gpio_spidev.cs, 1);
	gpio_set_value(gpio_spidev.sclk, 0);
	gpio_set_value(gpio_spidev.cs, 0);
}

static void gpio_spi_stop(void)
{
	gpio_set_value(gpio_spidev.cs, 1);
}

static void gpio_spi_get_access(void)
{
	gpio_spi_scl(0);
}

static int gpio_spi_xfer(unsigned int bytes, const void *out, void *in)
{
	unsigned char	in_byte  = 0U;
	unsigned char	out_byte = 0U;
	unsigned int	j;

	if ((out == NULL) && (in == NULL)) {
		return -1;
	}

	for (j = 0U; j < bytes; j++) {
		int i = 7;

		if (out != NULL) {
			out_byte = *(const uint8_t *)out++;
		}

		while (i >= 0) {
			gpio_spi_sda(!!(out_byte & (1 << i)));
			gpio_spi_scl(1);
			in_byte	|= gpio_spi_miso() << i;
			gpio_spi_scl(0);
			i--;
		}

		if (in != NULL) {
			*(uint8_t *)in++ = in_byte;
		}

		out_byte = 0U;
		in_byte  = 0U;
	}
	return 0;
}

struct spi_ops gpio_spidev_ops = {
	.get_access	= gpio_spi_get_access,
	.start		= gpio_spi_start,
	.stop		= gpio_spi_stop,
	.xfer		= gpio_spi_xfer,
};

struct spi_plat *gpio_spi_init(struct tpm_chip_data *chip_data)
{
	gpio_spidev.mode	= chip_data->gpio_spi_data.mode;
	gpio_spidev.cs		= chip_data->gpio_spi_data.cs_gpio;
	gpio_spidev.sclk	= chip_data->gpio_spi_data.sclk_gpio;
	gpio_spidev.mosi	= chip_data->gpio_spi_data.mosi_gpio;
	gpio_spidev.miso	= chip_data->gpio_spi_data.miso_gpio;
	gpio_spidev.reset_gpio	= chip_data->gpio_spi_data.reset_gpio;

	gpio_spidev.ops = &gpio_spidev_ops;

	return &gpio_spidev;
}