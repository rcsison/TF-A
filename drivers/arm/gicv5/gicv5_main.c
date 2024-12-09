/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <cdefs.h>

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>

#include <bl31/interrupt_mgmt.h>
#include <common/debug.h>
#include <drivers/arm/gicv5.h>

void __init gicv5_driver_init(void)
{
}

/*
 * the GIC's CPU interface should match exactly what the CPU itself implements.
 * Those are not easily discoverable but TF-A must be configured to match. When
 * FEAT_RME is implemented, all domains must be implemented to match all
 * security states. If not, EL3 is always in its own domain and we will have NS.
 * Don't check Secure to not list every SPD. It is expected that if it is being
 * used then it will be implemented.
 */
bool gicv5_has_interrupt_type(unsigned int type)
{
	/* RME systems have all domains implemented */
	if (is_feat_rme_supported()) {
		return true;
	}
	/* otherwise Realm won't be. NS and EL3 must be. Don't check secure. */
	if (type == INTR_TYPE_RL) {
		return false;
	}
	return true;
}

uint8_t gicv5_get_pending_interrupt_type(void)
{
	/* there is no pending interrupt expected */
	return INTR_TYPE_INVAL;
}

/* TODO: these will probably end up contexted. Make Linux work for now */
void gicv5_enable_ppis(void)
{
	uint64_t domainr = 0;

	/* the only ones described in the device tree at the moment */
	write_icc_ppi_domainr(domainr, PPI_PMUIRQ,	INTDMN_NS);
	write_icc_ppi_domainr(domainr, PPI_GICMNT,	INTDMN_NS);
	write_icc_ppi_domainr(domainr, PPI_CNTHP,	INTDMN_NS);
	write_icc_ppi_domainr(domainr, PPI_CNTV,	INTDMN_NS);
	write_icc_ppi_domainr(domainr, PPI_CNTPS,	INTDMN_NS);
	write_icc_ppi_domainr(domainr, PPI_CNTP,	INTDMN_NS);

	write_icc_ppi_domainr0_el3(domainr);
}
