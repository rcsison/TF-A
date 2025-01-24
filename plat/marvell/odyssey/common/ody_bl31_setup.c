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
#include <plat/common/platform.h>
#include <plat_ody.h>
#include <ody_debug.h>
#include <plat_dram.h>
#include <ody_mmap_utils.h>
#include <ody_ehf.h>
#include <ody_gic.h>
#include <ody-arch.h>
#include <ody-csr.h>
#include <ody-csr-plat.h>
#include "ody-csrs-rst.h"
#include "ody-sw-csrs.h"
#include <plat_mem_alloc.h>
#include <timers.h>
#include <hw_timers.h>

/*
 * Placeholder variables for copying the arguments that have been passed to
 * BL31 from BL2.
 */
static entry_point_info_t bl32_image_ep_info;
static entry_point_info_t bl33_image_ep_info;

void bl31_set_ap_boot_stat(uint64_t val)
{
	union ody_rst_cold_data2_sw data2;

	data2.u = CSR_READ(ODY_RST_COLD_DATAX(2));
	data2.s.ap_boot_stat = val;
	CSR_WRITE(ODY_RST_COLD_DATAX(2), data2.u);
}

/*******************************************************************************
 * Return a pointer to the 'entry_point_info' structure of the next image for the
 * security state specified. BL33 corresponds to the non-secure image type
 * while BL32 corresponds to the secure image type. A NULL pointer is returned
 * if the image does not exist.
 ******************************************************************************/
entry_point_info_t *bl31_plat_get_next_image_ep_info(uint32_t type)
{
	assert(sec_state_is_valid(type));

	if (type == NON_SECURE)
		return &bl33_image_ep_info;
	if (type == SECURE)
		return &bl32_image_ep_info;

	return NULL;
}

void __init bl31_early_platform_setup2(u_register_t arg0,
		u_register_t arg1, u_register_t arg2, u_register_t arg3)
{
	bl_params_t *params_from_bl2 = (bl_params_t *)arg0;
	bl_params_node_t *bl_params;

	bl31_set_ap_boot_stat(AP_BL31_BOOT_START);

	INFO("BL31 bl_params = %lx\n", (uintptr_t)arg0);

	/* Initialize the console */
	odyssey_console_boot_init();

	/* arg0 is head of bl_params_t list from BL2. Check if it is NULL */
	assert(params_from_bl2 != NULL);
	assert(params_from_bl2->h.type == PARAM_BL_PARAMS);
	assert(params_from_bl2->h.version >= VERSION_2);

	bl_params = params_from_bl2->head;

	fdt_ptr = (void *) arg1;

	ody_early_platform_setup();

	/*
	 * Copy BL33 and BL32 (if present), entry point information.
	 * They are stored in Secure RAM, in BL2's address space.
	 */
	while (bl_params) {
		if (bl_params->image_id == BL32_IMAGE_ID)
			bl32_image_ep_info = *bl_params->ep_info;

		if (bl_params->image_id == BL33_IMAGE_ID)
			bl33_image_ep_info = *bl_params->ep_info;

		bl_params = bl_params->next_params_info;
	}

	if (bl33_image_ep_info.pc == 0)
		panic();

	bl31_set_ap_boot_stat(AP_BL31_EARLY_PLAT_SETUP2_DONE);
}

void bl31_platform_setup(void)
{
	VERBOSE("%s\n", __func__);
	/* Set platform type */
	plat_ody_set_platform();

	ody_ehf_irq_setup();

	VERBOSE("BL31: Initialize GIC\n");
	/* Initialize GIC */
	plat_ody_gic_driver_init();
	plat_ody_gic_init();

	/* Initialize Timer */
	timers_init();

	ody_init_mmap_lock();

	VERBOSE("BL31: Initialize the power controller\n");
	/* Initialize the power controller */
	plat_pwrc_setup();

	odyssey_init_heap();
	VERBOSE("%s Done\n", __func__);

	bl31_set_ap_boot_stat(AP_BL31_PLAT_SETUP_DONE);
}

void bl31_plat_runtime_setup(void)
{
	VERBOSE("%s\n", __func__);
	timers_start();

	/* This API is platform dependent. It can be any boot time
	 * initialization that needs to be performed related to
	 * firmware services provided in BL31
	 */
	plat_ody_setup();

#ifdef ODY_RUNTIME_CONSOLE
	console_switch_state(CONSOLE_FLAG_RUNTIME);

	odyssey_console_runtime_init();
#else
#ifndef DEBUG
	console_uninit();
#endif
#endif

#if defined(PLAT_XLAT_TABLES_DYNAMIC)
	/* Unmap the nonsecure region */
	ody_mmap_remove_dynamic_region_with_sync(NS_IMAGE_BASE,
						      NS_IMAGE_MAX_SIZE);
#endif
	VERBOSE("%s Done\n", __func__);

	bl31_set_ap_boot_stat(AP_BL31_BOOT_DONE);
}

void __init bl31_plat_arch_setup(void)
{
	odyssey_setup_page_tables(BL31_BASE,
				BL31_END - BL31_BASE,
				BL_CODE_BASE,
				BL_CODE_END,
				BL_RO_DATA_BASE,
				BL_RO_DATA_END);
	enable_mmu_el3(0);

	bl31_set_ap_boot_stat(AP_BL31_PLAT_ARCH_SETUP_DONE);
}

void bl31_plat_warmboot_setup(void)
{
	unsigned int cpu_idx = plat_my_core_pos();

	if (cpu_idx == 0)
		plat_timer_enable(1);

}
