/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <assert.h>

#include <arch.h>
#include <arch_helpers.h>
#include <common/debug.h>
#include <common/interrupt_props.h>
#include <drivers/arm/gicv3.h>
#include "gicv3_private.h"

void gits_clear_ctlrenable(uintptr_t base)
{
	mmio_clrsetbits_32(base + GITS_CTLR,
			GITS_CTLR_ENABLED_BIT, 0U);
	assert((gits_read_ctlr(base + GITS_CTLR) & GITS_CTLR_ENABLED_BIT) == 0U);
	gits_wait_for_quiescent_bit(base);
}

void gits_set_ctlrenable(uintptr_t base)
{
	mmio_setbits_32(base + GITS_CTLR,
			GITS_CTLR_ENABLED_BIT);
	assert((gits_read_ctlr(base + GITS_CTLR) & GITS_CTLR_ENABLED_BIT) == GITS_CTLR_ENABLED_BIT);
}
