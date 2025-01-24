/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <platform_def.h>
#include <debug.h>
#include <libfdt.h>
#include <stdlib.h>
#include <assert.h>
#include <plat_irqs_def.h>
#include <plat_ody.h>
#include <plat_board_cfg.h>
#include <ody_utils.h>

#include <ody-arch.h>
#include <ody-csr.h>
#include "ody-csrs-ecam.h"
#include "ody-csrs-gpio.h"
#include "ody-csrs-rst.h"
#include "ody-csrs-tad.h"

/* for LEGACY logging, define DEBUG_ATF_DTS to enable debug logs */
#undef DEBUG_ATF_DTS

#if defined(MRVL_TF_LOG_MODULE)
#  undef MRVL_TF_LOG_MODULE
#  define MRVL_TF_LOG_MODULE  MRVL_TF_LOG_MODULE_PARSE
#  define debug_dts(...) (mrvl_tf_log_modules & MRVL_TF_LOG_MODULE) ? \
				tf_log(LOG_MARKER_NOTICE __VA_ARGS__) : (void)0
#elif DEBUG_ATF_DTS
#define debug_dts printf
#else
#define debug_dts(...) ((void) (0))
#endif

#ifdef ODY_PERSIST_DATA
/*
 * SW Persist Data address should match flash layout.
 * Default address, bus and CS
 * TODO Fix the address , bus and cs
 */
#define PERSIST_DATA_ADDR	0x1F90000
#define PERSIST_DATA_SPI_BUS	0
#define PERSIST_DATA_SPI_CS	0
#endif

void plat_fdt_tad_pmu_node_refresh(void)
{
	uint32_t tad_pmu_page_size;
	uint64_t rst_ap_available;
	uint32_t tad_page_size;
	uint32_t core_cnt = 0;
	void *fdt = fdt_ptr;
	const char *compat;
	uint32_t tad_cnt;
	uint32_t reg[4];
	uintptr_t base;
	size_t size;
	int offs, idx;

	/* Core count from RST block core present register */
	for (idx = 0; idx < 2; idx++) {
		rst_ap_available = CSR_READ(ODY_RST_AP_AVAILABLEX(idx));
		while (rst_ap_available) {
			rst_ap_available &= (rst_ap_available - 1);
			core_cnt++;
		}
	}

	/* Expect a minimum of one active cpu */
	if (core_cnt == 0) {
		ERROR("RST_PP_AVAILABLE can't be zero\n");
		panic();
	}

	/* Ensure /tad_pmu node present in Device Trees */
	offs = fdt_path_offset(fdt, "/tad_pmu");
	if (offs < 0) {
		INFO("TAD-PMU Device Tree node not found\n");
		return;
	}

	/* Marvell,ody-tad-pmu is the only supported compat string */
	compat = fdt_getprop(fdt, offs, "compatible", NULL);
	if (!compat || strcmp(compat, "marvell,ody-tad-pmu")) {
		INFO("Detected incompatible tad_pmu DT node\n");
		return;
	}

	/* Compute DT entries based on actual TADs present on silicon */
	tad_cnt = (core_cnt << 1);
	tad_page_size = ODY_TAD_BAR_E_TADX_PF_BAR0_SIZE +
				ODY_TAD_BAR_E_TADX_PF_BAR4_SIZE;
	size = tad_page_size * tad_cnt;
	base = ODY_TAD_BAR_E_TADX_PF_BAR0(0);

	/* Apply the Flat Device Tree manipulations */
	tad_cnt = cpu_to_fdt32((core_cnt << 1));
	tad_page_size = cpu_to_fdt32(ODY_TAD_BAR_E_TADX_PF_BAR0_SIZE +
				     ODY_TAD_BAR_E_TADX_PF_BAR4_SIZE);
	tad_pmu_page_size = cpu_to_fdt32(0x1000);

	reg[0] = cpu_to_fdt32(base >> 32);
	reg[1] = cpu_to_fdt32(base & 0xffffffff);
	reg[2] = cpu_to_fdt32(size >> 32);
	reg[3] = cpu_to_fdt32(size & 0xffffffff);

	/* Write into the Device Tree */
	fdt_setprop(fdt, offs, "tad-cnt", &tad_cnt, sizeof(tad_cnt));
	fdt_setprop(fdt, offs, "tad-page-size",
		    &tad_page_size, sizeof(tad_page_size));
	fdt_setprop(fdt, offs, "tad-pmu-page-size",
		    &tad_pmu_page_size, sizeof(tad_pmu_page_size));
	fdt_setprop(fdt, offs, "reg", reg, sizeof(reg));
}

int fdt_get_int32(const void *fdt, const char *prop,
					int offset)
{
	const uint32_t *reg;
	int val = 0;

	reg = fdt_getprop(fdt, offset, prop, NULL);
	if (!reg) {
		debug_dts("%s: cannot find property %s\n",
				 __func__, prop);
		return -1;
	}
	val = fdt32_to_cpu(*reg);

	return val;
}

uint64_t fdt_get_uint64(const void *fdt, const char *prop,
					int offset)
{
	const uint32_t *reg;
	uint64_t val = 0;

	reg = fdt_getprop(fdt, offset, prop, NULL);
	if (!reg) {
		WARN("%s: Cannot find property for prop %s\n",
				 __func__, prop);
		return -1;
	}
	/* To read the 64-bit property from DT, 8-byte aligned
	 * address is required as SCTLR_EL1/EL3(aa) - alignment
	 * check enable bit is set. Ex:MDIO address is 64-bit and
	 * fdt_getprop() might not return 8 byte aligned addr.
	 * to avoid alignment fault, the below code does 2 32-bit
	 * reads to obtain 64-bit addr.
	 */
	val = (uint64_t)fdt32_to_cpu(reg[0]) << 32;
	val |= (uint64_t)fdt32_to_cpu(reg[1]);

	return val;
}

int fdt_lookup_phandle(const void *fdt_addr, int offset,
		const char *prop_name)
{
	const uint32_t *phandle;

	phandle = fdt_getprop(fdt_addr, offset, prop_name, NULL);
	if (phandle)
		return fdt_node_offset_by_phandle(fdt_addr,
					fdt32_to_cpu(*phandle));
	else
		return -FDT_ERR_NOTFOUND;
}

void boot_device_from_strapx(void)
{
	ody_gpio_strap_t gpio_strap;
	int boot_medium;

	gpio_strap.u = CSR_READ(ODY_GPIO_STRAP);
	boot_medium = (gpio_strap.u) & 0x7;

	switch (boot_medium) {
	case ODY_RST_BOOT_METHOD_E_REMOTE:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_REMOTE;
		break;
#ifdef ODY_BOOT_METHOD_I3C
	case ODY_RST_BOOT_METHOD_E_I3C0:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_I3C;
		plat_ody_bcfg->bcfg.boot_dev.controller = 0;
		break;
	case ODY_RST_BOOT_METHOD_E_I3C1:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_I3C;
		plat_ody_bcfg->bcfg.boot_dev.controller = 1;
		break;
#endif
	case ODY_RST_BOOT_METHOD_E_SPI0_CS0:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_SPI;
		plat_ody_bcfg->bcfg.boot_dev.controller = 0;
		plat_ody_bcfg->bcfg.boot_dev.cs = 0;
		break;
	case ODY_RST_BOOT_METHOD_E_SPI0_CS1:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_SPI;
		plat_ody_bcfg->bcfg.boot_dev.controller = 0;
		plat_ody_bcfg->bcfg.boot_dev.cs = 1;
		break;
	case ODY_RST_BOOT_METHOD_E_SPI1_CS0:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_SPI;
		plat_ody_bcfg->bcfg.boot_dev.controller = 1;
		plat_ody_bcfg->bcfg.boot_dev.cs = 0;
		break;
	case ODY_RST_BOOT_METHOD_E_SPI1_CS1:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_SPI;
		plat_ody_bcfg->bcfg.boot_dev.controller = 1;
		plat_ody_bcfg->bcfg.boot_dev.cs = 1;
		break;
	default:
		plat_ody_bcfg->bcfg.boot_dev.boot_type = -ODY_BOOT_UNSUPPORTED;
		break;
	}
}

int parse_boot_device(const void *fdt, const int offset)
{
	char boot_device[16], *cs;
	const char *name;
	int len, val;
	int ret = 0;

	snprintf(boot_device, sizeof(boot_device), "BOOT-DEVICE");
	name = fdt_getprop(fdt, offset, boot_device, &len);
	if (!name) {
		ERROR("No %s is found in FDT\n", boot_device);
		plat_ody_bcfg->bcfg.boot_dev.controller = 0;
		return -1;
	}

	strlcpy(boot_device, name, sizeof(boot_device));
	boot_device[sizeof(boot_device) - 1] = '\0';

	VERBOSE("BOOT-DEVICE: %s\n", boot_device);
	/* Get boot type */
	if (!strncmp("SPI", boot_device, 3))
		val = ODY_BOOT_SPI;
	else if (!strncmp("I3C", boot_device, 3))
		val = ODY_BOOT_I3C;
	else if (!strncmp("REMOTE", boot_device, 6))
		val = ODY_BOOT_REMOTE;
	else
		val = -ODY_BOOT_UNSUPPORTED;

	plat_ody_bcfg->bcfg.boot_dev.boot_type = val;

	/* Get boot controller (only for SPI) */
	if (plat_ody_bcfg->bcfg.boot_dev.boot_type == ODY_BOOT_SPI) {
		if (!strncmp("SPI0", boot_device, 4))
			val = 0;
		else if (!strncmp("SPI1", boot_device, 4))
			val = 1;
		else
			val = -1;
	} else {
		val = -1;
		ret = -1;
	}

	plat_ody_bcfg->bcfg.boot_dev.controller = val;

	/* Get chip select used to boot (I3C and SPI) */
	if (plat_ody_bcfg->bcfg.boot_dev.boot_type == ODY_BOOT_SPI ||
	    plat_ody_bcfg->bcfg.boot_dev.boot_type == ODY_BOOT_I3C) {
		cs = strchr(boot_device, '_');
		if (!cs) {
			val = -1;
		} else {
			cs += 3; //Move pointer over "CS" string to point to boot CS
			val = (*cs - '0');
			if ((val != 0) &&
			    (val != 1)) {
				val = -1;
			}
		}
	} else {
		val = -1;
		ret = -1;
	}

	plat_ody_bcfg->bcfg.boot_dev.cs = val;

	return ret;
}

/*
 * Parse SPI Controller Config from FDT
 */
void parse_spi_config(const void *fdt)
{
	const uint32_t *preg, *reg;
	uint32_t addr;
	int node, bus = 0, cs = 0, parent_node[MAX_SPI_BUS] = { 0 };

	/* Parse for secure-spi config */
	node = fdt_node_offset_by_compatible(fdt, -1, "spi-flash");
	while (node > 0) {
		/* Get CS info */
		reg = fdt_getprop(fdt, node, "reg", NULL);
		if (reg) {
			cs = fdt32_to_cpu(*reg);
		} else {
			WARN("Missing reg field for SPI device\n");
			continue;
		}
		/* Read parent node to get bus num */
		preg = fdt_getprop(fdt, fdt_parent_offset(fdt, node),
				   "reg", NULL);
		if (preg) {
			addr = fdt32_to_cpu(*preg);
			if (addr == SPI_CTRL0_ADDR)
				bus = 0;
			else if (addr == SPI_CTRL1_ADDR)
				bus = 1;
			else {
				WARN("Invalid SPI bus address 0x%x\n", addr);
				continue;
			}
		} else {
			WARN("Missing reg field for SPI bus\n");
			continue;
		}
		if (fdt_getprop(fdt, node, "secure-spi", NULL)) {
			debug_dts("SPI:%d:%d: Marked Secure\n", bus, cs);
			plat_ody_bcfg->spi_cfg[bus].is_secure = 1;
			if (parent_node[bus] == 0)
				parent_node[bus] = fdt_parent_offset(fdt, node);
		}
		if (fdt_getprop(fdt, node, "u-boot,env", NULL)) {
			preg = fdt_getprop(fdt, node, "u-boot,efivar-offset", NULL);
			if (preg) {
				addr = fdt32_to_cpu(*preg);
				plat_ody_bcfg->spi_cfg[bus].has_efivar = 1;
				plat_ody_bcfg->spi_cfg[bus].efivar_offset = addr;
			} else {
				plat_ody_bcfg->spi_cfg[bus].has_efivar = 0;
				plat_ody_bcfg->spi_cfg[bus].efivar_offset = 0;
			}
		}
		plat_ody_bcfg->spi_cfg[bus].cs[cs] = 1;
		node = fdt_node_offset_by_compatible(fdt, node, "spi-flash");
	}
	/* Delete secure SPI node from fdt */
	for (bus = 0; bus < MAX_SPI_BUS; bus++) {
		if (parent_node[bus]) {
			if (fdt_nop_node(fdt_ptr, parent_node[bus]))
				WARN("Unable to delete secure SPI node at offset %d\n",
						parent_node[bus]);
			debug_dts("Deleted SPI%d node at offset %d\n", bus, parent_node[bus]);
		}
	}
}

/* Return numeric representation of the EBF field required. Return -1, if such
 * field isn't defined. Note that -1 can be value for the field.
 */
static long fdtebf_get_num(const void *fdt_addr, const char *prop,
		int base)
{
	long ret;
	int offset;
	const char *buf;
	int len;

	offset = fdt_path_offset(fdt_addr, "/marvell,ebf");
	buf = fdt_getprop(fdt_addr, offset, prop, &len);
	if (!buf) {
		debug_dts("No %s option is set in EBF.\n", prop);
		return -1;
	}
	ret = strtol(buf, NULL, base);

	return ret;
}

#ifdef ODY_PERSIST_DATA
static void get_persist_data_config(const void *fdt)
{
	const uint32_t *preg;
	uint32_t addr;
	int node;

	/* initialize with default values */
	plat_ody_bcfg->persist_cfg.offset = PERSIST_DATA_ADDR;
	plat_ody_bcfg->persist_cfg.bus = PERSIST_DATA_SPI_BUS;
	plat_ody_bcfg->persist_cfg.cs = PERSIST_DATA_SPI_CS;
	plat_ody_bcfg->persist_cfg.valid = 1;

	if (!fdt)
		return;

	/*
	 * override the default persist data config if the
	 * entry 'spi-flash' is in fdt
	 */

	node = fdt_node_offset_by_compatible(fdt, -1, "spi-flash");
	while (node > 0) {
		/* Get u-boot,env */
		if (fdt_getprop(fdt, node, "u-boot,env", NULL))	{
			preg = fdt_getprop(fdt, node, "reg", NULL);
			if (preg) {
				plat_ody_bcfg->persist_cfg.cs = fdt32_to_cpu(*preg);
				VERBOSE("fdt: cs 0x%x\n",
					(uint32_t) fdt32_to_cpu(*preg));
			}

			preg = fdt_getprop(fdt, fdt_parent_offset(fdt, node),
						"reg", NULL);
			if (preg) {
				VERBOSE("fdt: reg 0x%x\n",
					(uint32_t) fdt32_to_cpu(*preg));
				addr = fdt32_to_cpu(*preg);
				/* SPI node will have PCI addr, so map it */
				if (addr == SPI_CTRL0_ADDR)
					plat_ody_bcfg->persist_cfg.bus = 0;
				else if (addr == SPI_CTRL1_ADDR)
					plat_ody_bcfg->persist_cfg.bus = 1;
			}

			preg = fdt_getprop(fdt, node, "persist-offset", NULL);
			if (preg) {
				VERBOSE("fdt: persist offset 0x%x\n",
					(uint32_t) fdt32_to_cpu(*preg));
				plat_ody_bcfg->persist_cfg.offset = fdt32_to_cpu(*preg);
			}
			break;
		}
		node = fdt_node_offset_by_compatible(fdt, node, "spi-flash");
	}
}
#endif

static int ody_fdt_get(const void *fdt, int offset, const char *property, int base)
{
	const char *name;
	int len;

	name = fdt_getprop(fdt, offset, property, &len);
	if (!name) {
		INFO("No %s is found\n", property);
		return -1;
	} else {
		return (int)strtol(name, NULL, base);
	}
}

void ody_get_ch_mask(void *fdt, int offset)
{
	const char *str;
	int len;
	uint32_t dram_ch_mask;

	str = fdt_getprop(fdt, offset, "DDR-DMC-MASK", &len);
	if (str) {
		dram_ch_mask = (uint32_t) strtol(str, NULL, 16);
		VERBOSE("Board DMC mask 0x%x\n", dram_ch_mask);
	} else
		dram_ch_mask = 0x3;

	plat_ody_bcfg->bcfg.dmc_mask = dram_ch_mask;
}

void ody_fill_shoutdown_node(void *fdt)
{
	const char *shutdown_dev_name = "/shutdown-cfg";
	int shutdown_dev_off;
	uint32_t interrupt = 0;

	shutdown_dev_off = fdt_path_offset(fdt, shutdown_dev_name);
	if (shutdown_dev_off == -1) {
		ERROR("Missing shutdown device node from DT\n");
		return;
	}

	interrupt = cpu_to_fdt32(MCP_SPI_IRQ_NSEC(0));

	if (fdt_setprop(fdt, shutdown_dev_off, "interrupt", &interrupt,
			sizeof(interrupt))) {
		ERROR("Unable to set SHUTDOWN interrupt\n");
		return;
	}

	VERBOSE("Shutdown Interrupt set successfully\n");
}
static void ody_parse_dss_slot_config(void *fdt_addr)
{
	int dss = 0;
	long slot = 10;
	char property[32];

	for (dss = 0; dss < DSS_COUNT; dss++) {
		snprintf(property, sizeof(property), "DDR-MEM-DSS-SLOT.DSS%d", dss);
		slot = fdtebf_get_num(fdt_addr, (const char *)property, 10);
		if (slot > 9 || slot < 0)
			WARN("Out of valid mapping of DSS%d into DIMM slot indexes\n", dss);
		plat_ody_bcfg->bcfg.dss_to_dimm_slot[dss] = (uint8_t)slot;
	}
}

int plat_ody_fill_board_details(void)
{
	void *fdt = fdt_ptr;
	int offset, rc;

	rc = fdt_check_header(fdt);
	if (rc) {
		WARN("Invalid device tree\n");
		return rc;
	}

	offset = fdt_path_offset(fdt, "/marvell,ebf");
	if (offset < 0) {
		WARN("FDT node not found\n");
		return offset;
	}

	ody_get_ch_mask(fdt, offset);

	if (parse_boot_device(fdt, offset) < 0) {
		WARN("Boot device not found in FDT, Default to SPI-0\n");
		plat_ody_bcfg->bcfg.boot_dev.controller = 0;
		plat_ody_bcfg->bcfg.boot_dev.boot_type = ODY_BOOT_SPI;
	}

	ody_parse_dss_slot_config(fdt);


	VERBOSE("Retrieve shutdown-cfg from FDT\n");
	ody_fill_shoutdown_node(fdt);

	plat_ody_bcfg->bcfg.gpio_shutdown_ctl_in =
					ody_fdt_get(fdt, offset, "GPIO-SHUTDOWN-CTL-IN", 0);
	/* The new format is hex and allows for node id and polarity
	 * packed into the value. We don't use them right now and mask
	 * them out.
	 */
	if (plat_ody_bcfg->bcfg.gpio_shutdown_ctl_in != -1)
		plat_ody_bcfg->bcfg.gpio_shutdown_ctl_in &= 0xff;

	plat_ody_bcfg->bcfg.gpio_shutdown_ctl_out =
					ody_fdt_get(fdt, offset, "GPIO-SHUTDOWN-CTL-OUT", 0);
	/* The new format is hex and allows for node id and polarity
	 * packed into the value. We don't use them right now and mask
	 * them out.
	 */
	if (plat_ody_bcfg->bcfg.gpio_shutdown_ctl_out != -1)
		plat_ody_bcfg->bcfg.gpio_shutdown_ctl_out &= 0xff;


	return 0;
}
