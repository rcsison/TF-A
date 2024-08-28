/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>

#ifndef TPM2_CHIP_H
#define TPM2_CHIP_H

#define BYTE		U(0x1)
#define WORD		U(0x2)
#define DWORD		U(0x4)

#define TPM_READ	U(0x1)
#define TPM_WRITE	U(0x2)

struct tpm_chip_data {
	uint8_t locality;
	unsigned long timeout_msec_a, timeout_msec_b;
	unsigned long timeout_msec_c, timeout_msec_d;
	uint16_t address;
};

#endif /* TPM2_CHIP_H */
