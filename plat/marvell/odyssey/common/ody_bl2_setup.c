/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch_helpers.h>
#include <assert.h>
#include <bl_common.h>
#include <ody_def.h>
#include <plat_ody.h>
#include <ody_ecam.h>
#include <libfdt.h>
#include <timers.h>
#include <hw_timers.h>
#include <desc_image_load.h>
#include <plat_mem_alloc.h>
#include <ody-sw-csrs.h>
#include "ody-csrs-rst.h"

static meminfo_t bl2_tzram_layout __aligned(CACHE_WRITEBACK_GRANULE_INTERNAL);

static inline void bl2_set_ap_boot_stat(uint64_t val)
{
	union ody_rst_cold_data2_sw data2;

	data2.u = CSR_READ(ODY_RST_COLD_DATAX(2));
	data2.s.ap_boot_stat = val;
	CSR_WRITE(ODY_RST_COLD_DATAX(2), data2.u);
}

/* Early platform initialization with the MMU and data caches disabled */
void bl2_el3_early_platform_setup(u_register_t arg0, u_register_t arg1,
			       u_register_t arg2, u_register_t arg3)
{
	bl2_set_ap_boot_stat(AP_BL2_BOOT_START);

	plat_ody_set_platform();

	/* Early CPU initialization, Errata workarounds etc. */
	plat_ody_cpu_setup();

	fdt_pack(fdt_ptr);

	/* Initialize the boot console */
	odyssey_console_boot_init();

	/* Allow BL2 to access the whole Trusted RAM */
	bl2_tzram_layout.total_base = TZRAM_RAM_BASE;
	bl2_tzram_layout.total_size = TZRAM_RAM_SIZE;

	ody_early_platform_setup();

	odyssey_init_heap();

	/* Initialize and register platform IO devices */
	plat_odyssey_io_setup(BL31_IMAGE_ID);

	bl2_set_ap_boot_stat(AP_BL2_EARLY_PLAT_SETUP_DONE);
}

void bl2_platform_setup(void)
{
	VERBOSE("Initialize SAM\n");
	/* Init SAM ASC regions */
	ody_init_sam_asc();

	/* Initialize timer (for delay functionality) */
	timers_init();

	VERBOSE("Load configurations from FDT\n");
	plat_ody_fill_board_details();
	VERBOSE("Internal ECAM init - start\n");

	/* Disable access to TSN before scanning internal PCIe devices
	 * to address the errata workaround IPBUTSC-126
	 */
	{
		union ody_rst_cold_data2_sw data2;

		data2.u = CSR_READ(ODY_RST_COLD_DATAX(2));
		data2.s.tsn_ecam_scans_active = 1;
		CSR_WRITE(ODY_RST_COLD_DATAX(2), data2.u);

		/* PCI init */
		ody_pci_init();

		data2.u = CSR_READ(ODY_RST_COLD_DATAX(2));
		data2.s.tsn_ecam_scans_active = 0;
		CSR_WRITE(ODY_RST_COLD_DATAX(2), data2.u);
	}

	VERBOSE("Internal ECAM init - End\n");

	bl2_set_ap_boot_stat(AP_BL2_PLAT_SETUP_DONE);
}

void bl2_el3_plat_arch_setup(void)
{
	/* BL2 TZRAM memory map */
	odyssey_setup_page_tables(bl2_tzram_layout.total_base,
				  bl2_tzram_layout.total_size,
				  BL_CODE_BASE,
				  BL_CODE_END,
				  BL_RO_DATA_BASE,
				  BL_RO_DATA_END);

	/* Enable MMU translation */
	enable_mmu_el3(0);

#ifdef IMAGE_BL2
	/*
	 * NOTE: this should be invoked only ONCE, from BL2.
	 * Clear the board config memory to ensure that values from a previous
	 * boot are not used (this memory is not auto-cleared after soft reset).
	 */
	memset((void *)BOARD_CFG_BASE, 0, BOARD_CFG_MAX_SIZE);
#endif

	bl2_set_ap_boot_stat(AP_BL2_PLAT_ARCH_SETUP_DONE);
}

/*******************************************************************************
 * Reference to structures which holds the arguments which need to be passed
 * to BL31
 ******************************************************************************/

meminfo_t *bl2_plat_sec_mem_layout(void)
{
	return &bl2_tzram_layout;
}

int bl2_plat_handle_post_image_load(unsigned int image_id)
{
	int err = 0;
	unsigned long el_status;
	unsigned int mode;
	uintptr_t bl33_fdt_address;
	bl_mem_params_node_t *bl_mem_params = get_bl_mem_params_node(image_id);

	if (bl_mem_params == NULL) {
		assert(bl_mem_params);
		return -1;
	}

	switch (image_id) {
	case BL31_IMAGE_ID:
		bl_mem_params->ep_info.args.arg1 = (unsigned long)fdt_ptr;
		/*
		 * Flush data to PoC ,because when booting
		 * to BL31 caches will be turned off
		 */
		flush_dcache_range((uintptr_t)fdt_ptr, fdt_totalsize(fdt_ptr));
		break;
#ifdef AARCH64
	case BL32_IMAGE_ID:
		bl_mem_params->ep_info.spsr = 0;
		break;
#endif

	case BL33_IMAGE_ID:
		/* Figure out what mode we enter the non-secure world in */
		el_status = read_id_aa64pfr0_el1() >> ID_AA64PFR0_EL2_SHIFT;
		el_status &= ID_AA64PFR0_ELX_MASK;

		if (el_status)
			mode = MODE_EL2;
		else
			mode = MODE_EL1;
		/* BL33 expects to receive the primary CPU MPID (through r0) */
		bl_mem_params->ep_info.args.arg0 = 0xffff & read_mpidr();
		bl_mem_params->ep_info.spsr = SPSR_64(mode, MODE_SP_ELX, DISABLE_ALL_EXCEPTIONS);

		bl33_fdt_address = bl_mem_params->image_info.image_base +
					bl_mem_params->image_info.image_size;
		VERBOSE("BL33: Image base: %lx, Image size: %d\n",
			bl_mem_params->image_info.image_base, bl_mem_params->image_info.image_size);
		VERBOSE("BL33: FDT address: %lx, FDT size: %d\n",
			bl33_fdt_address, fdt_totalsize(fdt_ptr));

		memcpy((void *)bl33_fdt_address, fdt_ptr, fdt_totalsize(fdt_ptr));

		/*
		 * Flush data to PoC ,because when booting
		 * to BL33 caches will be turned off
		 */
		flush_dcache_range(bl33_fdt_address, fdt_totalsize(bl33_fdt_address));

		/* Pass FDT address and size to BL33 */
		bl_mem_params->ep_info.args.arg1 = bl33_fdt_address;
		bl_mem_params->ep_info.args.arg2 = fdt_totalsize(fdt_ptr);
#ifdef AARCH64
		bl_mem_params->ep_info.args.arg4 = mode;
#endif

		break;

	}

	bl2_set_ap_boot_stat(AP_BL2_BOOT_DONE);

	return err;
}
