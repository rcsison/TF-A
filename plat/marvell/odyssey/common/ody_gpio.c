/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch_helpers.h>
#include <assert.h>
#include <debug.h>
#include <lib/psci/psci.h>
#include <errno.h>
#include <drivers/arm/gic_common.h>
#include <drivers/arm/gicv3.h>
#include <plat/common/platform.h>
#include <platform_def.h>
#include <bl31/interrupt_mgmt.h>

#include <ody_gpio.h>
#include <ody_irqs_def.h>
#include <ody_ehf.h>

#include "ody-arch.h"
#include "ody-csr.h"
#include "ody-csrs-gpio.h"

int gpio_set_out(int pin)
{
	ody_gpio_tx_set_t gpio_tx_set;
	ody_gpio_bit_cfgx_t gpio_bit_cfg;

	gpio_tx_set.u = 0;
	gpio_tx_set.s.set = (1ULL << pin);
	CSR_WRITE(ODY_GPIO_TX_SET, gpio_tx_set.u);
	gpio_bit_cfg.u = CSR_READ(ODY_GPIO_BIT_CFGX(pin));
	gpio_bit_cfg.s.tx_oe = 1;
	gpio_bit_cfg.s.pin_sel = 0;
	CSR_WRITE(ODY_GPIO_BIT_CFGX(pin), gpio_bit_cfg.u);
	return 0;
}

int gpio_clr_out(int pin)
{
	ody_gpio_bit_cfgx_t gpio_bit_cfg;
	ody_gpio_tx_clr_t gpio_tx_clr;

	gpio_tx_clr.u = 0;
	gpio_tx_clr.s.clr = (1ULL << pin);
	CSR_WRITE(ODY_GPIO_TX_CLR, gpio_tx_clr.u);
	gpio_bit_cfg.u = CSR_READ(ODY_GPIO_BIT_CFGX(pin));
	gpio_bit_cfg.s.pin_sel = 0;
	gpio_bit_cfg.s.tx_oe = 1;
	CSR_WRITE(ODY_GPIO_BIT_CFGX(pin), gpio_bit_cfg.u);
	return 0;
}


