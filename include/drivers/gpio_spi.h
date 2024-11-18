/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef GPIO_SPI_H
#define GPIO_SPI_H

#include "drivers/spi.h"

struct gpio_spi_data {
	uint8_t cs_gpio, sclk_gpio, mosi_gpio, miso_gpio, reset_gpio;
	unsigned long spi_delay_us;
	int flags;
	uint32_t mode;
};

struct spi_plat *gpio_spi_init(struct gpio_spi_data *spi_data);

#endif /* GPIO_SPI_H */

