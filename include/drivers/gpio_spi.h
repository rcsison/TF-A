/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef GPIO_SPI_H
#define GPIO_SPI_H

#include <stdint.h>

struct spi_config {
	unsigned long spi_delay_us;
	int flags;
	unsigned int mode;
};

struct spi_plat {
	struct spi_config spi_config;
	const struct spi_ops *ops;
};

struct gpio_spi_data {
	uint8_t cs_gpio, sclk_gpio, mosi_gpio, miso_gpio, reset_gpio;
};

struct spi_ops {
	void (*get_access)(void);
	void (*start)(void);
	void (*stop)(void);
	int (*xfer)(unsigned int bitlen, const void *dout, void *din);
};

struct spi_plat *gpio_spi_init(struct gpio_spi_data *spi_data,
							struct spi_config spi_config);

#endif /* GPIO_SPI_H */
