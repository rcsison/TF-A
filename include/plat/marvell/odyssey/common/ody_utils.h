/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_UTILS_H__
#define __ODY_UTILS_H__

#include <arch_helpers.h>

#define IS_ODY_PN(midr, partnum)			\
	(((midr) >> MIDR_PN_SHIFT & MIDR_PN_MASK) == (partnum))

#define IS_ODY_VAR(midr, partnum, hi)				\
	(IS_ODY_PN(midr, partnum) &&				\
	 (((midr) >> MIDR_VAR_SHIFT & MIDR_VAR_MASK) == (hi) - 1))	\

#define IS_ODY_PASS(midr, partnum, hi, low)			\
	(IS_ODY_VAR(midr, partnum, hi) &&				\
	 (((midr) >> MIDR_REV_SHIFT & MIDR_REV_MASK) == (low)))

#define ody_read8(addr)       (*(volatile uint8_t *)(addr))
#define ody_read16(addr)      ody_le16_to_cpu(*(volatile uint16_t *)(addr))
#define ody_read32(addr)      ody_le32_to_cpu(*(volatile uint32_t *)(addr))
#define ody_read64(addr)      ody_le64_to_cpu(*(volatile uint64_t *)(addr))

#define ody_write8(addr, val) (*(volatile uint8_t *)(addr) = (val))
#define ody_write16(addr, val)        (*(volatile uint16_t *)(addr) = ody_cpu_to_le16((val)))
#define ody_write32(addr, val)        (*(volatile uint32_t *)(addr) = ody_cpu_to_le32((val)))
#define ody_write64(addr, val)        (*(volatile uint64_t *)(addr) = ody_cpu_to_le64((val)))

/**
 * Builds a bit mask given the required size in bits.
 *
 * @param bits   Number of bits in the mask
 * @return The mask
 */
static inline uint64_t ody_build_mask(uint64_t bits)
{
	if (bits == 64)
		return -1;

	return ~((~0x0ull) << bits);
}

/**
 * Extract bits out of a number
 *
 * @param input  Number to extract from
 * @param lsb    Starting bit, least significant (0-63)
 * @param width  Width in bits (1-64)
 *
 * @return Extracted number
 */
static inline uint64_t ody_bit_extract(uint64_t input, int lsb, int width)
{
	uint64_t result = input >> lsb;

	result &= ody_build_mask(width);
	return result;
}

/**
 * Extract sgined bits out of a number
 *
 * @param input  Number to extract from
 * @param lsb    Starting bit, least significant (0-63)
 * @param width  Width in bits (1-64)
 *
 * @return Extracted number
 */
static inline int64_t ody_bit_extracts(uint64_t input, int lsb, int width)
{
	int64_t result = input >> lsb;

	result <<= 64 - width;
	result >>= 64 - width;
	return result;
}

/**
 * Insert bits into a number
 *
 * @param original Original data, before insert
 * @param input    Data to insert
 * @param lsb    Starting bit, least significant (0-63)
 * @param width  Width in bits (1-64)
 *
 * @return Number with inserted bits
 */
static inline uint64_t ody_bit_insert(uint64_t original, uint64_t input, int lsb, int width)
{
	uint64_t mask = ody_build_mask(width);
	uint64_t result = original & ~(mask << lsb);

	result |= (input & mask) << lsb;
	return result;
}

#endif /* __ODY_UTILS_H__ */
