/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <cdefs.h>

#include <arch.h>
#include <arch_features.h>
#include <arch_helpers.h>

#include <bl31/interrupt_mgmt.h>
#include <common/debug.h>
#include <drivers/arm/gicv5.h>

static void irs_configure_wire(uintptr_t base_addr, uint32_t wire, uint8_t domain)
{
	write_IRS_SPI_SELR(base_addr, wire);
	WAIT_FOR_VIDLE(base_addr, IRS_SPI_STATUSR);

	write_IRS_SPI_DOMAINR(base_addr, domain);
	WAIT_FOR_VIDLE(base_addr, IRS_SPI_STATUSR);
}

static void irs_enable(const struct gicv5_irs *config)
{
	uint32_t spi_base, spi_range;
	uintptr_t base_addr = config->el3_config_frame;

	spi_base  = EXTRACT(IRS_IDR7_SPI_BASE, read_IRS_IDR7(base_addr));
	spi_range = EXTRACT(IRS_IDR6_SPI_IRS_RANGE, read_IRS_IDR6(base_addr));

	if (spi_range == 0) {
		assert(config->num_spis == 0);
	}

	/* default all wires to the NS domain */
	for (uint32_t i = spi_base; i < spi_base + spi_range; i++) {
		irs_configure_wire(base_addr, i, INTDMN_NS);
	}

	for (uint32_t i = 0; i < config->num_spis; i++) {
		assert((config->spis[i].id >= spi_base) &&
		       (config->spis[i].id < spi_base + spi_range));

		irs_configure_wire(base_addr, config->spis[i].id, config->spis[i].domain);

		/* don't (can't) configure TM of wires for other domains */
		if (config->spis[i].domain == INTDMN_EL3) {
			write_IRS_SPI_CFGR(base_addr, config->spis[i].tm);
			WAIT_FOR_VIDLE(base_addr, IRS_SPI_STATUSR);
		}
	}
}

void __init gicv5_driver_init(void)
{
	for (size_t i = 0; i < plat_gicv5_driver_data.num_irss; i++) {
		irs_enable(&plat_gicv5_driver_data.irss[i]);
	}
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
