/*
 * Copyright (c) 2021, ARM Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <libfdt.h>

#include <common/debug.h>
#include <common/fdt_fixup.h>
#include <common/fdt_wrappers.h>
#include <common/tf_crc32.h>

#include <lib/mmio.h>

#include <sunxi_mmap.h>
#include <sunxi_private.h>

#ifdef SUNXI_GENERATE_SERIAL
/**
 * sunxi_store_serial() - Generate serial number and write to DTB
 * @fdt:	address of DTB blob in memory
 *
 * Generate a hopefully unique serial number based on the SID ID numbers.
 * The SID is a secure device holding, among other information, a few registers
 * with apparently unique serial numbers. With "secure boot" enabled, access
 * to the SID is restricted to secure world.
 * Using the same algorithm that U-Boot is using for years now, generate a
 * 64-bit serial number from the first four SID registers. On some SoCs there
 * is little variation in the last three of those four registers, so use a
 * CRC function to generate a more unique value.
 * Store this value in the standard "serial-number" property of the DTB.
 *
 * Return 0 on success, a negative libfdt error number otherwise.
 */
static int sunxi_store_serial(void *fdt)
{
	uint32_t sid[4], crc;
	char serial_str[17];
	int i;

	for (i = 0; i < 4; i++) {
		sid[i] = mmio_read_32(SUNXI_SID_BASE + 0x200 + i * 4);
	}
	crc = tf_crc32(0, (uint8_t *)&sid[1], 12);
	snprintf(serial_str, sizeof(serial_str), "%08x%08x", sid[0], crc);

	return fdt_set_serial(fdt, serial_str);
}

#else	/* SUNXI_GENERATE_SERIAL */
static int sunxi_store_serial(void *fdt)
{
	return 0;
}
#endif

void sunxi_prepare_dtb(void *fdt)
{
	int ret;

	if (fdt == NULL || fdt_check_header(fdt) != 0) {
		return;
	}

	ret = fdt_open_into(fdt, fdt, 0x10000);
	if (ret < 0) {
		ERROR("Preparing devicetree at %p: error %d\n", fdt, ret);
		return;
	}

#ifdef SUNXI_BL31_IN_DRAM
	/* Reserve memory used by Trusted Firmware. */
	if (fdt_add_reserved_memory(fdt, "tf-a@40000000", BL31_BASE,
				    BL31_LIMIT - BL31_BASE)) {
		WARN("Failed to add reserved memory nodes to DT.\n");
	}
#endif

	sunxi_soc_fdt_fixup(fdt);

	if (sunxi_psci_is_scpi()) {
		ret = fdt_add_cpu_idle_states(fdt, sunxi_idle_states);
		if (ret < 0) {
			WARN("Failed to add idle states to DT: %d\n", ret);
		}
	}

	ret = sunxi_store_serial(fdt);
	if (ret) {
		WARN("Failed to add serial number to DT.\n");
	}

	ret = fdt_pack(fdt);
	if (ret < 0) {
		ERROR("Failed to pack devicetree at %p: error %d\n",
		      fdt, ret);
	}

	clean_dcache_range((uintptr_t)fdt, fdt_blob_size(fdt));
	INFO("Changed devicetree.\n");
}
