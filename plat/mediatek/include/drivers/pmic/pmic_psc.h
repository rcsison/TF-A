/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PMIC_PSC_H
#define PMIC_PSC_H

#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

enum pmic_psc_reg_name {
	RG_PWRHOLD,
	RG_CRST,
	RG_SMART_RST_SDN_EN,
	RG_SMART_RST_MODE,
};

struct pmic_psc_reg {
	u16 reg_addr;
	u16 reg_mask;
	u16 reg_shift;
};

struct pmic_psc_config {
	int (*read_field)(u32 reg, u32 *val, u32 mask, u32 shift);
	int (*write_field)(u32 reg, u32 val, u32 mask, u32 shift);
	const struct pmic_psc_reg *regs;
	const u32 reg_size;
};

#define PMIC_PSC_REG(_reg_name, addr, shift) \
	[_reg_name] = {			\
		.reg_addr = addr,	\
		.reg_mask = 0x1,	\
		.reg_shift = shift,	\
	}

int enable_pmic_smart_reset(bool enable);
int enable_pmic_smart_reset_shutdown(bool enable);
int platform_cold_reset(void);
int platform_power_hold(bool hold);
int pmic_psc_register(const struct pmic_psc_config *psc);

#endif /* PMIC_PSC_H */
