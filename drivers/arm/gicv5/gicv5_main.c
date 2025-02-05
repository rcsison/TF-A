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

/*
 * Check for a bad platform configuration.
 * Irrelevant by the time we make it to release
 */
static bool probe_component(uintptr_t base_addr, uint8_t component)
{
#if DEBUG
	uint32_t aidr = read_IRI_AIDR(base_addr);

	if (EXTRACT(IRI_AIDR_COMPONENT, aidr) != component) {
		ERROR("GICv5 frame belongs to wrong component\n");
		return false;
	}

	if (EXTRACT(IRI_AIDR_ARCH_MAJOR, aidr) != IRI_AIDR_ARCH_MAJOR_V5) {
		ERROR("Bad GICv5 major version\n");
		return false;
	}

	/* there was a bump in architecture and we've not updated the driver */
	assert(EXTRACT(IRI_AIDR_ARCH_MINOR, aidr) == IRI_AIDR_ARCH_MINOR_P0);
#endif

	return true;
}

static bool iwb_domain_supported(uint32_t idr0, uint8_t domain)
{
	return !!(EXTRACT(IWB_IDR0_DOMAINS, idr0) & (1 << domain));
}

static void iwb_configure_domainr(uintptr_t base_addr, struct gicv5_wire_props wire)
{
	uint32_t reg_offset = (wire.id % 16) * 2;
	uint32_t reg_index = wire.id / 16;
	uint32_t val = read_IWB_WDOMAINR(base_addr, reg_index) &
		       ~(IWB_WDOMAINR_DOMAINX_MASK << reg_offset);

	write_IWB_WDOMAINR(base_addr, reg_index, val | wire.domain << reg_offset);
}

static void iwb_configure_wtmr(uintptr_t base_addr, struct gicv5_wire_props wire)
{
	uint32_t reg_offset = wire.id % 32;
	uint32_t reg_index = wire.id / 32;
	uint32_t val = read_IWB_WTMR(base_addr, reg_index) & ~(1 << reg_offset);

	write_IWB_WTMR(base_addr, reg_index, val | wire.tm << reg_offset);
}

static void iwb_enable(const struct gicv5_iwb *config)
{
	uintptr_t base_addr = config->config_frame;
	uint32_t idr0;
	uint16_t num_regs;

	assert(probe_component(base_addr, IRI_AIDR_COMPONENT_IWB));

	idr0 = read_IWB_IDR0(base_addr);
	num_regs = EXTRACT(IWB_IDR0_IWRANGE, idr0) + 1;

	/* initialise all wires as disabled */
	for (int i = 0; i < num_regs; i++) {
		write_IWB_WENABLER(base_addr, i, 0);
	}

	/* default all wires to the NS domain */
	for (int i = 0; i < num_regs * 2; i++) {
		write_IWB_WDOMAINR(base_addr, i, 0x55555555);
	}

	for (uint32_t i = 0; i < config->num_wires; i++) {
		assert(iwb_domain_supported(idr0, config->wires[i].domain));
		assert(config->wires[i].id <= num_regs * 32);

		iwb_configure_domainr(base_addr, config->wires[i]);
		iwb_configure_wtmr(base_addr, config->wires[i]);
	}

	write_IWB_CR0(base_addr, IWB_CR0_IWBEN_BIT);
	WAIT_FOR_IDLE(base_addr, IWB_WENABLE_STATUSR);
	WAIT_FOR_IDLE(base_addr, IWB_WDOMAIN_STATUSR);
	WAIT_FOR_IDLE(base_addr, IWB_CR0);
}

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

	assert(probe_component(base_addr, IRI_AIDR_COMPONENT_IRS));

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
	for (size_t i = 0; i < plat_gicv5_driver_data.num_iwbs; i++) {
		iwb_enable(&plat_gicv5_driver_data.iwbs[i]);
	}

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
