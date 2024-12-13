/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <bl_common.h>          /* For ARRAY_SIZE */
#include <debug.h>
#include <assert.h>
#include <string.h>
#include <tools_share/firmware_image_package.h>
#include <drivers/io/io_driver.h>
#include <drivers/io/io_fip.h>
#include <drivers/io/io_storage.h>
#include <drivers/io/io_xcp.h>
#include <ody_io_xcp.h>
#include <platform_def.h>
#include <plat_board_cfg.h>
#include <string.h>

#include <ody_io_storage.h>
#include <plat_ody.h>

/* IO devices */
static uintptr_t bl31_dev_handle;
static uintptr_t bl33_dev_handle;

static const io_dev_connector_t *xcp_dev_con;

static int spi_boot_try;

#define SPI_FORCE_X1_READ       0x20
#define SPI_FORCE_LEGACY_MODE   0x40

static const int spi_boot_method[] = {
	0,				/* Use native mode */
	SPI_FORCE_X1_READ,		/* Disable QuadSPI read */
	SPI_FORCE_LEGACY_MODE		/* Force legacy mode */
};

static int open_bl31_image(const uintptr_t spec);
static int open_bl33_image(const uintptr_t spec);

struct plat_io_policy {
	uintptr_t *dev_handle;
	const char *tim_filename;
	const char *filename;
	struct ody_xcp_dev_spec *dev_spec;
	int (*check)(const uintptr_t spec);
} __aligned(8);

static struct ody_xcp_dev_spec dev_specs[] = {
	[BL31_IMAGE_ID] = {
		.spec.offset = 0,
		.spec.length = 0xc0000,
		.signature = ODY_XCP_SPEC_SIGNATURE,
		.tim_name = "bl31.timb",
		.file_name = "bl31.bin",
		.file_size = 0xc0000,
		.tim_file_list = NULL,
		.tim_file_list_entries = NULL,
		.tim_list_entry_index = -1,
		.xcp_id = ODY_XCP_ID_CCP,
		.state = ODY_XCP_S_IDLE,
		.file_address_secure = true,
		.override_boot = false,
		.secondary_boot = false,
	},
#if defined(BUILD_UEFI)
	[BL33_IMAGE_ID] = {
		.spec.offset = 0,
		.spec.length = 0x810000,
		.signature = ODY_XCP_SPEC_SIGNATURE,
		.tim_name = "uefi.timb",
		.file_name = "edk2.fd",
		.file_size = 0x810000,
		.tim_file_list = NULL,
		.tim_file_list_entries = NULL,
		.tim_list_entry_index = -1,
		.xcp_id = ODY_XCP_ID_CCP,
		.state = ODY_XCP_S_IDLE,
		.file_address_secure = false,
		.override_boot = false,
		.secondary_boot = false,
	},
#else
	[BL33_IMAGE_ID] = {
		.spec.offset = 0,
		.spec.length = 0x200000,
		.signature = ODY_XCP_SPEC_SIGNATURE,
		.tim_name = "uboot.timb",
		.file_name = "u-boot-nodtb.bin",
		.file_size = 0x200000,
		.tim_file_list = NULL,
		.tim_file_list_entries = NULL,
		.tim_list_entry_index = -1,
		.xcp_id = ODY_XCP_ID_CCP,
		.state = ODY_XCP_S_IDLE,
		.file_address_secure = false,
		.override_boot = false,
		.secondary_boot = false,
	},
#endif
};

/* By default, ARM platforms load images from the FIP. Now, it is changed
 * to non-FIP format
 */
static const struct plat_io_policy policies[] = {
	[BL31_IMAGE_ID] = {
		.dev_handle = &bl31_dev_handle,
		.tim_filename = "bl31.timb",
		.filename = "bl31.bin",
		.dev_spec = &dev_specs[BL31_IMAGE_ID],
		.check = open_bl31_image,
	},
	[BL33_IMAGE_ID] = {
		.dev_handle = &bl33_dev_handle,
#if defined(BUILD_UEFI)
		.tim_filename = "uefi.timb",
		.filename = "uefi.bin",
#else
		.tim_filename = "uboot.timb",
		.filename = "u-boot-nodtb.bin",
#endif
		.dev_spec = &dev_specs[BL33_IMAGE_ID],
		.check = open_bl33_image,
	},
};

static int open_bl31_image(const uintptr_t spec)
{
	return io_dev_init(bl31_dev_handle, spec);
}

static int open_bl33_image(const uintptr_t spec)
{
	return io_dev_init(bl33_dev_handle, spec);
}

static const char *spi_boot_method_to_string(int method)
{
	switch (method) {
	case 0:
		return "X4";
	case SPI_FORCE_X1_READ:
		return "X1";
	case SPI_FORCE_LEGACY_MODE:
		return "legacy";
	default:
		return "unknown";
	}
}

int plat_try_next_boot_source(void)
{
	const char *method;

	switch (plat_ody_bcfg->bcfg.boot_dev.boot_type) {
	case ODY_BOOT_SPI:
		method = spi_boot_method_to_string(
			spi_boot_method[spi_boot_try]);
		ERROR("Could not load image using SPI in %s mode\n", method);
		spi_boot_try++;
		if (spi_boot_try < ARRAY_SIZE(spi_boot_method)) {
			method = spi_boot_method_to_string(
					spi_boot_method[spi_boot_try]);
			NOTICE("Try SPI %s mode\n", method);
			return 1;
		}
	}

	return 0;
}

void plat_odyssey_io_setup(int image_id)
{
	int io_result;

	io_result = register_io_dev_xcp(&xcp_dev_con);
	if (io_result) {
		ERROR("register_io_dev_xcp fail err %d\n", io_result);
	}
	assert(io_result == 0);

	switch (image_id) {
	case BL31_IMAGE_ID:
		break;
	case BL33_IMAGE_ID:
		break;
	default:
		ERROR("%s: Unsupported image id %u\n", __func__, image_id);
		break;
	}
}

int bl2_plat_handle_pre_image_load(unsigned int image_id)
{
	uintptr_t spec = (uintptr_t)policies[image_id].dev_spec;
	int io_result;

	VERBOSE("%s %d\n", __func__, image_id);
	io_result = io_dev_open(xcp_dev_con, spec, policies[image_id].dev_handle);
	return io_result;
}

/* Return an IO device handle and specification which can be used to access
 * an image. Use this to enforce platform load policy
 */
int plat_get_image_source(unsigned int image_id, uintptr_t *dev_handle,
			  uintptr_t *image_spec)
{
	int result;
	const struct plat_io_policy *policy;

	assert(image_id < ARRAY_SIZE(policies));

	if (image_id == FIP_IMAGE_ID) {
		ERROR("%s: Image ID is FIP_IMAGE_ID\n", __func__);
		return -ENOENT;
	}

	policy = &policies[image_id];
	result = policy->check((uintptr_t)policy->dev_spec);
	if (image_id > BL33_IMAGE_ID || image_id < BL31_IMAGE_ID) {
		ERROR("%s: Unknown image id %u\n", __func__, image_id);
		return -ENOENT;
	}

	*dev_handle = *(policy->dev_handle);
	*image_spec = (uintptr_t)policy->dev_spec;
	return result;
}
