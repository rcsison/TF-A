/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <ody-arch.h>
#include <ody_ecam.h>
#include <ody_utils.h>
#include <platform_def.h>
#include <plat_ody_config.h>
#include <plat_board_cfg.h>
#include <plat_ody.h>
#include <ody_irqs_def.h>

#include "ody-csrs-ecam.h"
#include "ody-csrs-gpio.h"
#include "ody-csrs-gic.h"
#include "ody-csrs-gti.h"
#include "ody-csrs-iobn.h"
#include "ody-csrs-pccbr.h"
#include "ody-csrs-pccpf.h"
#include "ody-csrs-pem.h"
#include "ody-csrs-smmu.h"
#include "ody-csrs-spi.h"
#include "scmi_proto_mrvl.h"

/* for LEGACY logging, define DEBUG_ATF_ECAM to enable debug logs */
#undef DEBUG_ATF_ECAM

#define BAR_ALLOC_MAX_RETRIES	48

#if defined(MRVL_TF_LOG_MODULE)
#  undef MRVL_TF_LOG_MODULE
#  define MRVL_TF_LOG_MODULE  (MRVL_TF_LOG_MODULE_GEN_ECAM | MRVL_TF_LOG_MODULE_PLAT_ECAM)
#  define debug_io(...) ((mrvl_tf_log_modules & MRVL_TF_LOG_MODULE) ? \
			 tf_log(LOG_MARKER_NOTICE __VA_ARGS__) : (void)0)
#  define debug_plat_ecam(...) (mrvl_tf_log_modules & MRVL_TF_LOG_MODULE) ? \
			tf_log(LOG_MARKER_NOTICE __VA_ARGS__) : (void)0
#elif DEBUG_ATF_ECAM
#define debug_io printf
#define debug_plat_ecam printf
#else
#define debug_io(...)	((void) (0))
#define debug_plat_ecam(...) ((void) (0))
#endif

/*
 * Platform methods
 */
extern const struct ecam_platform_defs plat_ops;

static struct ecam_device ecam_bridges[ODY_ECAM_MAX_DEV];

/*
 * Global ecam_device instance
 */
static struct ecam_device ecam_dev;

static uint64_t get_bar_val_from_enhanced_allocation(
	struct pcie_config *pconfig, int bar, int cap_offset)
{
	uint32_t cap, header;
	uint64_t baseh, basel;
	int entry_size, bei, num_of_entries;

	cap = ody_read32((uint8_t *) pconfig + cap_offset);
	num_of_entries = ECAM_PCCPF_XXX_EA_CAP_HDR_NUM_ENTRIES(cap);

	/* Skip EA capabilities header, go to first EA Entry */
	cap_offset += 4;
	while (num_of_entries) {
		header = ody_read32(ECAM_EA_HEADER_ADDR(
					pconfig, cap_offset));

		entry_size = ECAM_EA_ES(header);
		bei = ECAM_EA_BEI(header);
		if (bei == bar) {
			baseh = 0;
			basel = ody_read32(ECAM_EA_BASEL_ADDR(
						pconfig, cap_offset));
			if (basel & ECAM_EA_IS_64)
				baseh = ody_read32(ECAM_EA_BASEH_ADDR(
							pconfig, cap_offset));
			basel &= ECAM_EA_FIELD_MASK;

			return (baseh << 32) | basel;
		}
		/* Calculate offset to the next EA entry */
		cap_offset += ECAM_EA_END_OFFSET(entry_size);
		num_of_entries--;
	}
	return 0;
}

static uint64_t get_bar_val_from_pccpf_xxx_bar(struct pcie_config *pconfig,
	int bar)
{
	uint64_t baseh, basel;

	baseh = 0;
	basel = pconfig->baseaddress_reg[bar];
	if (basel & ECAM_PCCPF_XXX_BARXL_IS_64)
		baseh = pconfig->baseaddress_reg[bar + 1];

	basel &= ECAM_PCCPF_XXX_BARXL_LBAB_MASK;
	return (baseh << 32) | basel;
}

uint64_t get_bar_val(struct pcie_config *pconfig, int bar)
{
	uint32_t cap;
	/* Capability offset in bytes */
	int cap_offset = pconfig->cap_pointer;
	uint8_t ttl = BAR_ALLOC_MAX_RETRIES;

	while (((cap_offset != 0x00)
		&& (cap_offset != 0xFF)) && ttl--) {
		cap = ody_read32((uint8_t *) pconfig + cap_offset);
		if (ECAM_PCCPF_XXX_E_CAP_HDR_PCIEID(cap) ==
		    ECAM_PCIEID_ENHANCED_ALLOCATION_CAP_ID)
			/* Found EA */
			return get_bar_val_from_enhanced_allocation(
					pconfig, bar, cap_offset);

		cap_offset = ECAM_PCCPF_XXX_E_CAP_HDR_NCP(cap);
	}

	if ((cap_offset == 0xFF) || (!ttl))
		ERROR("%s cap_offset 0x%x ttl = %d something wrong\n",
			       __func__, cap_offset, ttl);

	return get_bar_val_from_pccpf_xxx_bar(pconfig, bar);
}

#ifdef DEBUG_ATF_IO
static void print_config_space(struct pcie_config *pconfig)
{
	int i;

	debug_io("************pcie config(%x:%x)***************\n",
		 pconfig->devid, pconfig->vendor_id);

	debug_io(" class_code\t\t::%6x\n", pconfig->class_code);
	debug_io(" header_type\t\t::%2x\n", (uint8_t) pconfig->header_type);
	for (i = 0; i < 6; i++)
		debug_io(" baseaddress_reg[%d]\t::%x\n", i,
			 pconfig->baseaddress_reg[i]);
	debug_io(" sub_system_vendor_id\t::%4x\n",
		 pconfig->sub_system_vendor_id);
	debug_io(" sub_system_id\t\t::%4x\n", pconfig->sub_system_id);
	debug_io(" cap_pointer\t\t::%2x\n", pconfig->cap_pointer);
	debug_io(" interrupt_line\t::%2x\n", pconfig->interrupt_line);
	debug_io(" interrupt_pin\t\t::%2x\n", pconfig->interrupt_pin);

	debug_io("**********************************************\n");
}
#else
static inline void print_config_space(struct pcie_config *pconfig)
{
}
#endif

int enable_msix(uint64_t config_base, uint8_t cap_pointer, uint16_t *table_size,
		uint8_t *bir)
{
	struct msix_cap *msicap;
	/* enable MSI-X */
	while (cap_pointer) {
		msicap = (struct msix_cap *)(config_base + cap_pointer);
		if (msicap->cap_ID == ECAM_PCIEID_MSIX_CAP_ID) {
			msicap->messagecontrol |= (1 << 15);
			*table_size = (msicap->messagecontrol & 0x3ff) + 1;
			*bir = (msicap->table_offset_and_bir & 0x7);
			break;
		}
		cap_pointer = msicap->next_pointer;
	}
	return 0;

}

static inline int smmu_get_irq(int smmunr, int vectornr)
{
/*
 * Suppress warning about unused variable is_context_irq (When there is no
 * SMMU devs, than SMMU_SPI_IRQ is always -1)
 */
#if SMMU_SPI_IRQ_DEVS > 0
	uint8_t is_context_irq;

	assert(smmunr < SMMU_SPI_IRQ_DEVS);
	/*
	 * Check if the requested vectornr is in range of SMMU CTX irqs
	 * (as per SMMU_INT_VEC_E)
	 */
	is_context_irq = (vectornr < (SMMU_NUM_CONTEXTS * 2)) ? 1 : 0;
	return SMMU_SPI_IRQ(smmunr, is_context_irq);
#else
	return -1;
#endif
}

static void init_uaa(uint64_t config_base, uint64_t config_size)
{
	struct pcie_config *pconfig = (struct pcie_config *)config_base;
	uint8_t cap_pointer = pconfig->cap_pointer;
	uint16_t table_size = 0;
	uint8_t bir = 0;
	uint64_t vector_base = 0;
	int i, uaa_irq;
	uint32_t *sctl = (uint32_t *) (config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	union ody_pccpf_xxx_vsec_ctl vsec_ctl;
	union ody_pccpf_xxx_cmd cmd;

	vsec_ctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_CTL);

	/* Bypass SMMU translation for MSIx delivery, since we pretend
	 * UAA as non PCI device for non secure world
	 */
	*sctl |= 0x1;
	debug_io("Marking MSIX for UAA as phys(SMMU bypass)\n");

	assert(vsec_ctl.s.inst_num < UAA_SPI_IRQ_DEVS);
	uaa_irq = UAA_SPI_IRQ(vsec_ctl.s.inst_num);

	/* enable bus master for uaa, not like 8xxx always en */
	cmd.u = ody_read32(config_base + ODY_PCCPF_XXX_CMD);
	cmd.s.me = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_CMD, cmd.u);

	debug_io("UAA(%d) init called config_base:%lx size:%lx\n",
		 vsec_ctl.s.inst_num, config_base, config_size);
	print_config_space(pconfig);
	enable_msix(config_base, cap_pointer, &table_size, &bir);
	/* initialise MSI-X Vector table */

	if (table_size) {
		debug_io("table_size :%x bir:%1x\n", table_size, bir);
		vector_base = get_bar_val(pconfig, bir);
		debug_io("MSI-X vector base:%lx\n", vector_base);

		/* configure interrupt vectors first */
		for (i = 0; i < table_size; i++) {
			ody_write64(vector_base,
				(i % 2) ? ODY_GICD_CLRSPI_NSR : ODY_GICD_SETSPI_NSR);
			vector_base += 8;
			printf("\r"); /* Need to revisit and remove this workaround */
			ody_write64(vector_base, uaa_irq);
			vector_base += 8;
			debug_io("UAA(%d): Vector:%d address :%lx irq:%d\n",
				 vsec_ctl.s.inst_num, i,
				 ((i % 2) ? ODY_GICD_CLRSPI_NSR : ODY_GICD_SETSPI_NSR),
				 uaa_irq);
		}
	}
}

static void init_gti(uint64_t config_base, uint64_t config_size)
{
	struct pcie_config *pconfig = (struct pcie_config *)config_base;
	int i;
	uint8_t cap_pointer, bir = 0;
	uint16_t table_size = 0;
	uint32_t *sctl = (uint32_t *) (config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	uint64_t vector_base = 0, msg = 0;

	debug_io("GTI init called config_base:%lx size:%lx\n",
		config_base, config_size);
	cap_pointer = pconfig->cap_pointer;
	print_config_space(pconfig);

	enable_msix(config_base, cap_pointer, &table_size, &bir);

	/* initialise MSI-X Vector table */
	if (table_size) {
		vector_base = get_bar_val(pconfig, bir);
		debug_io("table_size :%x bir:%1x\n", table_size, bir);
		debug_io("MSI-X vector base:%lx\n", vector_base);
	}

	/* configure interrupt vectors */
	for (i = 0; i < table_size; i++) {
		if (i < ODY_GTI_INT_VEC_E_TX_TIMESTAMP)
			ody_write64(vector_base,
				(i % 2) ? ODY_GICD_CLRSPI_NSR : ODY_GICD_SETSPI_NSR);
		else
			ody_write64(vector_base, ODY_GICD_SETSPI_NSR);

		vector_base += 8;
		if (i == ODY_GTI_INT_VEC_E_WATCHDOG ||
		    i == ODY_GTI_INT_VEC_E_WATCHDOG_CLEAR) {
			assert(GTI_WATCHDOG_SPI_IRQ_DEVS > 0);
			msg = GTI_WATCHDOG_SPI_IRQ(0);
		} else {
			msg = 0x100000000ULL; /* Masked */
		}
		ody_write64(vector_base, msg);
		vector_base += 8;
		debug_io("GTI: Vector:%d address :%lx irq:%lu\n", i,
			(i % 2 && i < ODY_GTI_INT_VEC_E_TX_TIMESTAMP) ?
			ODY_GICD_CLRSPI_NSR : ODY_GICD_SETSPI_NSR,
			msg);
	}
	*sctl |= 0x1;
}

static void init_iobn(uint64_t config_base, uint64_t config_size)
{
	struct pcie_config *pconfig = (struct pcie_config *)config_base;
	union ody_pccpf_xxx_vsec_ctl vsec_ctl;

	vsec_ctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_CTL);
	/* avoid 'unused' warning if IO debugging is not enabled */
	(void)vsec_ctl;

	debug_io("IOBN(%d) init called config_base:%lx size:%lx\n",
		vsec_ctl.s.inst_num, config_base, config_size);

	print_config_space(pconfig);

	/* invoke family-specific API */
	ody_init_iobn(config_base, config_size);
}

static void init_gpio(uint64_t config_base, uint64_t config_size)
{
	union ody_pccpf_xxx_vsec_sctl vsec_sctl;

	debug_plat_ecam("GPIO init called config_base:%lx size:%lx\n",
			config_base, config_size);

	/* Block can have mix of secure and non-secure MSI-X interrupts */
	vsec_sctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	vsec_sctl.s.msix_sec_en = 1;
	vsec_sctl.s.msix_sec_phys = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_VSEC_SCTL, vsec_sctl.u);
}

#if (ENABLE_MPAM_FOR_LOWER_ELS)
static void init_dss(uint64_t config_base, uint64_t config_size)
{
	union ody_pccpf_xxx_msix_cap_hdr msix_cap_hdr;
	union ody_pccpf_xxx_vsec_sctl vsec_sctl;

	/* Enable MSIX delivery via PCCPF_XXX_MSIX_CAP_HDR[MSIXEN]. */
	msix_cap_hdr.u = ody_read32(config_base +
					 ODY_PCCPF_XXX_MSIX_CAP_HDR);
	msix_cap_hdr.s.msixen = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_MSIX_CAP_HDR,
			 msix_cap_hdr.u);

	debug_plat_ecam("DSS MSIx init config_base:%lx size:%lx 0x%x\n",
			config_base, config_size,
			ody_read32(config_base + ODY_PCCPF_XXX_MSIX_CAP_HDR));

	vsec_sctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	vsec_sctl.s.msix_sec_en = 1;
	vsec_sctl.s.msix_sec = 1;
	vsec_sctl.s.msix_sec_phys = 1;
	vsec_sctl.s.msix_phys = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_VSEC_SCTL, vsec_sctl.u);
	debug_plat_ecam("DSS VSEC_SCTL 0x%x\n", ody_read32(config_base + ODY_PCCPF_XXX_VSEC_SCTL));
}
#endif
static void init_mcp(uint64_t config_base, uint64_t config_size)
{
	union ody_pccpf_xxx_msix_cap_hdr msix_cap_hdr;
	union ody_pccpf_xxx_vsec_sctl vsec_sctl;
	union ody_pccpf_xxx_vsec_ctl vsec_ctl;

	vsec_ctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_CTL);

	if (vsec_ctl.s.inst_num != XCPN_MCP)
		return;

	/* Enable MSIX delivery via PCCPF_XXX_MSIX_CAP_HDR[MSIXEN]. */
	msix_cap_hdr.u = ody_read32(config_base +
			ODY_PCCPF_XXX_MSIX_CAP_HDR);
	msix_cap_hdr.s.msixen = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_MSIX_CAP_HDR,
			msix_cap_hdr.u);

	debug_plat_ecam("XCP MSIx init config_base:%lx size:%lx 0x%x\n",
			config_base, config_size,
			ody_read32(config_base + ODY_PCCPF_XXX_MSIX_CAP_HDR));

	vsec_sctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	vsec_sctl.s.msix_sec_en = 0;
	vsec_sctl.s.msix_sec = 0;
	vsec_sctl.s.msix_sec_phys = 0;
	vsec_sctl.s.msix_phys = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_VSEC_SCTL, vsec_sctl.u);
	debug_plat_ecam("XCP VSEC_SCTL 0x%x\n", ody_read32(config_base + ODY_PCCPF_XXX_VSEC_SCTL));
}

static void init_xspi(uint64_t config_base, uint64_t config_size)
{
	union ody_pccpf_xxx_vsec_sctl vsec_sctl;
	struct pcie_config *pconfig = (struct pcie_config *)config_base;
	uint8_t cap_pointer = pconfig->cap_pointer;
	uint32_t *sctl = (uint32_t *) (config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	uint16_t table_size = 0;
	uint8_t bir = 0, i = 0, spi_id;
	uint64_t vector_base;

	VERBOSE("xSPI init called config_base:%lx size:%lx\n",
			config_base, config_size);

	/* Block can have mix of secure and non-secure MSI-X interrupts */
	vsec_sctl.u = ody_read32(config_base + ODY_PCCPF_XXX_VSEC_SCTL);
	*sctl |= 0x1;

	enable_msix(config_base, cap_pointer, &table_size, &bir);
	if (config_base & 0x8000)
		spi_id = 1;
	else
		spi_id = 0;

	vsec_sctl.s.msix_sec_en = 0;
	vsec_sctl.s.msix_sec_phys = 0;
	vsec_sctl.s.msix_phys = 1;
	ody_write32(config_base + ODY_PCCPF_XXX_VSEC_SCTL, vsec_sctl.u);
	if (table_size) {
		vector_base = get_bar_val(pconfig, bir);
		for (i = 0; i < table_size; i++) {
			ody_write64(vector_base, (i % 2) ?
				 ODY_GICD_CLRSPI_NSR : ODY_GICD_SETSPI_NSR);
			VERBOSE("xSPI vector_base%d 0x%lx 0x%lx\n", spi_id,
				(long) vector_base, (long)ody_read64(vector_base));
			vector_base += 8;
			ody_write64(vector_base, XSPI_SPI_IRQ(spi_id));
			VERBOSE("xSPI vector_base%d 0x%lx 0x%lx\n", spi_id,
				(long) vector_base, (long)ody_read64(vector_base));
			vector_base += 8;
		}
	}

	CSR_MODIFY(c, ODY_SPIX_CLK_CTRL(spi_id),
			c.s.spi_sclk_force = 1;
			c.s.spi_imsc_shadow = 1;);
}

/*
 * This is the callback structure that holds callback for
 * different devices.
 */
struct ecam_init_callback init_callbacks[] = {
	{0xa00a, 0x177d, init_gpio},
	{0xa00f, 0x177d, init_uaa},
	{0xa017, 0x177d, init_gti},
	{0xa027, 0x177d, init_iobn},
	{0xa06b, 0x177d, init_iobn},
	{0xa094, 0x177d, init_iobn},
	{0xa067, 0x177d, init_mcp},
	{0xa09b, 0x177d, init_xspi},
#if (ENABLE_MPAM_FOR_LOWER_ELS)
	{0xa090, 0x177d, init_dss},
#endif
	{ECAM_INVALID_DEV_ID, 0, 0},	//no more callbacks
};

static inline int ody_bus_is_rsl(struct ecam_device *device)
{
	return (device->ecam == 0 && device->domain == 0 &&
		(device->bus > 0 && device->bus < 5));
}

/*
 * Initialize ECAM device structure
 */
static void ody_ecam_dev_init(struct ecam_device *device, unsigned int ecam)
{
	device->base_addr = ECAM_PF_BAR2(ecam);
	device->ecam = ecam;
}

/*
 * Method to use probe_callbacks structure defined in
 * SoC-specific ECAM files to determine if given device should
 * be hidden from non-secure world.
 */
static int ody_call_probe(uint64_t pconfig)
{
	ody_pccpf_xxx_id_t pccpf_id;
	struct ecam_probe_callback *probe_callbacks;
	int rc, i = 0;

	probe_callbacks = ody_plat_get_ecam_probes();
	if (!probe_callbacks)
		return 1;

	pccpf_id.u = ody_read32(pconfig + ODY_PCCPF_XXX_ID);

	if (pccpf_id.s.devid == ECAM_INVALID_DEV_ID)
		return -1;

	for (i = 0; probe_callbacks[i].devid != ECAM_INVALID_DEV_ID; i++) {
		if (probe_callbacks[i].devid == pccpf_id.s.devid
		    && probe_callbacks[i].vendor_id == pccpf_id.s.vendid) {
			debug_io("'calling io_probe ... %lx\n",
				 (uint64_t) probe_callbacks[i].io_probe);
			rc = probe_callbacks[i].io_probe(probe_callbacks[i].call_count);
			probe_callbacks[i].call_count++;
			return rc;
		}
	}

	return 1;
}

/*
 * Method to initialize given device if matched in init_callbacks definition.
 */
static void ody_call_init(uint64_t pconfig)
{
	struct ecam_init_callback *plat_init_callbacks;
	ody_pccpf_xxx_id_t pccpf_id;
	int i = 0;

	pccpf_id.u = ody_read32(pconfig + ODY_PCCPF_XXX_ID);

	for (i = 0; init_callbacks[i].devid != ECAM_INVALID_DEV_ID; i++) {
		if (init_callbacks[i].devid == pccpf_id.s.devid
		    && init_callbacks[i].vendor_id == pccpf_id.s.vendid) {
			debug_io("'calling io_init ... %lx\n",
				 (uint64_t) init_callbacks[i].io_init);
			init_callbacks[i].io_init(pconfig,
						  sizeof(struct pcie_config));
		}
	}

	/* Look for plat_init_callbacks */
	plat_init_callbacks = ody_plat_get_ecam_inits();
	if (!plat_init_callbacks)
		return;

	i = 0;
	for (i = 0; plat_init_callbacks[i].devid != ECAM_INVALID_DEV_ID; i++) {
		if (plat_init_callbacks[i].devid == pccpf_id.s.devid
		    && plat_init_callbacks[i].vendor_id == pccpf_id.s.vendid) {
			debug_io("'calling plat_io_init ... %lx\n",
				 (uint64_t) plat_init_callbacks[i].io_init);
			plat_init_callbacks[i].io_init(pconfig,
						sizeof(struct pcie_config));
		}
	}
}

static unsigned int prev_ns_func;
static void ody_ari_capability(struct ecam_device *device)
{
	ody_pccpf_xxx_vsec_ctl_t vsec_ctl;
	unsigned int act_func;
	uint64_t pconfig;

	if (device->func == 0)
		prev_ns_func = 0;

	/* Store the actual function number */
	act_func = device->func;

	/* Read pconfig for previous, valid function */
	device->func = prev_ns_func;
	pconfig = plat_ops.get_dev_config(device);

	/* Program ARI capability properly */
	vsec_ctl.u = ody_read32(pconfig + ODY_PCCPF_XXX_VSEC_CTL);
	vsec_ctl.s.nxtfn_ns = act_func;
	ody_write32(pconfig + ODY_PCCPF_XXX_VSEC_CTL, vsec_ctl.u);

	/* Update prev_ns_func value */
	device->func = act_func;
	prev_ns_func = device->func;
}

static inline int ody_dev_is_bridge(uint64_t pconfig)
{
	ody_pccpf_xxx_id_t pccpf_id;

	pccpf_id.u = ody_read32(pconfig + ODY_PCCPF_XXX_ID);
	if ((pccpf_id.s.devid & 0xff) == 0x02)
		return 1;

	return 0;
}

static void ody_ecam_dev_enumerate(struct ecam_device *device)
{
	uint64_t pconfig;
	int rc;
	union ody_pccpf_xxx_vsec_ctl vsec_ctl;
	union ody_pccpf_xxx_vsec_sctl vsec_sctl;

	/* Get address of the device */
	pconfig = plat_ops.get_dev_config(device);
	if (!pconfig) {
		debug_io("%s: Unable to get config domain %d bus %d dev %d func %d\n", __func__,
			device->domain, device->bus,
			device->dev, device->func);
		return;
	}

	/* reset the PCCPF_XXX_VSEC_CTL[NXTFN_NS] and PCCPF_XXX_VSEC_SCTL
	 * [NXTFN_S] with zero as BDK might have built the ARI chain
	 * and needs to be reset before configuring it
	 */
	if (ody_bus_is_rsl(device)) {
		debug_io("%s: reset NXTFN for ARI devices\n", __func__);
		vsec_ctl.u = ody_read32(pconfig + ODY_PCCPF_XXX_VSEC_CTL);
		vsec_ctl.s.nxtfn_ns = 0;
		ody_write32(pconfig + ODY_PCCPF_XXX_VSEC_CTL, vsec_ctl.u);
		vsec_sctl.u =  ody_read32(pconfig + ODY_PCCPF_XXX_VSEC_SCTL);
		vsec_sctl.s.nxtfn_s = 0;
		ody_write32(pconfig + ODY_PCCPF_XXX_VSEC_SCTL, vsec_sctl.u);
	}

	/* Call platform-specific method for secure settings */
	rc = plat_ops.get_secure_settings(device, pconfig);
	if (!rc) {
		debug_io("%s: Unable to get secure settings\n", __func__);
		return;
	}

	/* Call probe function on device (if probe method exist) */
	rc = ody_call_probe(pconfig);
	if (rc < 0) {
		debug_io("%s: %u:%u:%u:%u:%u returned 0xFFFF\n",
			__func__, device->ecam, device->domain,
			device->bus, device->dev, device->func);
		return;
	}

	if (!rc) {
		debug_io("%s: Probe returned with rc=%d\n", __func__, rc);
		if (ody_bus_is_rsl(device))
			plat_ops.disable_func(device);
		else
			plat_ops.disable_dev(device);
		return;
	}

	/* Call init function on device */
	ody_call_init(pconfig);

	debug_io("%s: E%u:DOM%u:B%u:D%u:F%u ECAM:0x%lx,secure:%u,scp:%u,mcp:%u\n",
		 __func__, device->ecam, device->domain,
		 device->bus, device->dev, device->func, pconfig,
		 device->config.s.is_secure, device->config.s.is_scp_secure,
		 device->config.s.is_mcp_secure);

	/*
	 * For RSL bus, configure secure settings for function,
	 * otherwise configure device
	 */
	if (ody_bus_is_rsl(device)) {
		if (device->config.s.is_secure) {
			plat_ops.disable_func(device);
		} else {
			ody_ari_capability(device);
			plat_ops.enable_func(device);
		}
	} else {
		if (device->config.s.is_secure) {
			plat_ops.disable_dev(device);
		} else {
			plat_ops.enable_dev(device);
		}
	}
	/*
	 * Program SSID for the device if applicable for
	 * the platform
	 */
	if (plat_ops.program_ssid) {
		debug_io("%s: programming platform ssid...\n", __func__);
		plat_ops.program_ssid(device, pconfig);
	}

	debug_io("%s: pconfig: 0x%lx, value: 0x%x\n", __func__, pconfig,
		ody_read32(pconfig));

	if (ody_dev_is_bridge(pconfig)) {
		ody_pccbr_xxx_bus_t sbus;

		sbus.u = ody_read32(pconfig + ODY_PCCBR_XXX_BUS);
		if (sbus.s.sbnum != 0) {
			/* Add to brigdes list */
			ecam_bridges[device->dev].bus = sbus.s.sbnum;
			debug_io("Adding bridge=%d to list...\n",
				  sbus.s.sbnum);
		}
	}
}

static void ody_rsl_enumerate(struct ecam_device *device)
{
#ifdef ODY_ECAM_DEBUG
	unsigned int level_prev = 0;
	unsigned long logmod_prev = 0;

	if ((device->domain == 0) && (device->bus == 4)) {
		logmod_prev = mrvl_tf_log_modules;
		level_prev = tf_log_get_max_level();

		mrvl_tf_log_modules |= MRVL_TF_LOG_MODULE_PLAT_ECAM |
				MRVL_TF_LOG_MODULE_GEN_ECAM;
		tf_log_set_max_level(LOG_LEVEL_VERBOSE);
	}
#endif

	/*
	 * Enumerate new RSL BUS, reset prev_ns_func counter
	 */
	prev_ns_func = 0;
	for (device->func = 0;
	     device->func < ODY_ECAM_MAX_FUNC;
	     device->func++) {
		device->dev = 0;
		ody_ecam_dev_enumerate(device);
	}

#ifdef ODY_ECAM_DEBUG
	if ((device->domain == 0) && (device->bus == 4)) {
		tf_log_set_max_level(level_prev);
		mrvl_tf_log_modules = logmod_prev;
	}
#endif
}

static void ody_dev_on_bus_enumerate(struct ecam_device *device)
{
	for (device->dev = 0;
	     device->dev < ODY_ECAM_MAX_DEV;
	     device->dev++) {
		device->func = 0;
		ody_ecam_dev_enumerate(device);
	}
}

static void ody_bus_enumerate(struct ecam_device *device)
{
	debug_io("%s: E%u:DOM%u:B%u\n",
		 __func__, device->ecam, device->domain, device->bus);

	plat_ops.enable_bus(device);

	ody_dev_on_bus_enumerate(device);
}

static void ody_scan_bridge(struct ecam_device *device)
{
	int bridge;

	for (bridge = 0; bridge < ODY_ECAM_MAX_DEV; bridge++) {
		/* Disable buses that does not exist */
		if (plat_ops.is_bus_disabled(device)) {
			plat_ops.disable_bus(device);
			continue;
		}
		/* We've got bus bridge */
		if (device->bus == ecam_bridges[bridge].bus) {
			plat_ops.enable_bus(device);
			if (plat_ops.skip_bus(device))
				return;

			if (ody_bus_is_rsl(device)) {
				ody_rsl_enumerate(device);
			} else {
				ody_dev_on_bus_enumerate(device);
			}

			ecam_bridges[bridge].bus = 0;
			continue;
		}
	}
}

static void ody_domain_setup(struct ecam_device *device)
{
	/* Scan bus 0 for all bridges */
	device->bus = 0;
	ody_bus_enumerate(device);

	/* Now go through all found bridges */
	for (device->bus = 1;
	     device->bus < ODY_ECAM_MAX_BUS;
	     device->bus++) {
		ody_scan_bridge(device);
	}
}

static void ody_ecam_setup(unsigned int ecam)
{
	struct ecam_device *device = &ecam_dev;
	unsigned int domain_count;

	VERBOSE("%s ecam id %d\n", __func__, ecam);
	ody_ecam_dev_init(device, ecam);
#ifdef HW_DOMAIN_CNT
	domain_count = plat_ops.get_domain_count(device);
#else
	domain_count = 3;
#endif

	for (device->domain = 0;
	     device->domain < domain_count;
	     device->domain++) {
		if (!plat_ops.is_domain_present(device))
			continue;
		ody_domain_setup(device);
	}
}

void ody_pci_init(void)
{
	unsigned int ecam_count, ecam;

	ecam_count = plat_ops.get_ecam_count();
	VERBOSE("%s ecam count %d\n", __func__, ecam_count);
	for (ecam = 0; ecam < ecam_count; ecam++)
		ody_ecam_setup(ecam);
}
