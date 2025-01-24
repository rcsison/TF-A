/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch.h>
#include <lib/smccc.h>
#include <platform_def.h>
#include <services/arm_arch_svc.h>
#include <lib/xlat_tables/xlat_tables_v2.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <libfdt.h>

#include <ody-arch.h>
#include <ody_utils.h>
#include <ody_def.h>
#include <plat_board_cfg.h>
#include <plat_ody.h>
#include "ody-csrs-fus.h"
#include "ody-csrs-fuse.h"

void *fdt_ptr = (void *)~0;
ody_platform_t __ody_platform;

plat_ody_board_cfg_t * const plat_ody_bcfg = (void *)BOARD_CFG_BASE;

/*
 * Check if plat_ody_board_cfg_t  fits in the memory region reserved
 * for these structures to make sure we do not modify
 * not-preserved memory.
 */
CASSERT(sizeof(plat_ody_board_cfg_t)  < BOARD_CFG_MAX_SIZE,
	plat_ody_board_cfg_t__is_larger_then__BOARD_CFG_MAX_SIZE);


/*
 *  Read Fuse Range
 */
static uint64_t ody_fuse_read_range(int fuse, int width)
{
	int first = fuse >> 6;
	int last = (fuse + width - 1) >> 6;
	uint64_t dat = CSR_READ(ODY_FUS_CACHEX(first));
			dat >>= fuse & 63;

	if (first != last) {
		uint64_t dat2 = CSR_READ(ODY_FUS_CACHEX(last));

		dat2 <<= 64 - (fuse & 63);
		dat |= dat2;
	}

	return dat & ody_build_mask(width);
}

void add_map_record(unsigned long addr, unsigned long size, unsigned int attr)
{
	/* Round up to sensible boundary */
	mmap_add_region(ROUND_DOWN(addr, 2*1024*1024),
			ROUND_DOWN(addr, 2*1024*1024),
			ROUND_UP(size, 2*1024*1024),
			attr);
}

void odyssey_setup_page_tables(uintptr_t total_base,
				size_t total_size,
				uintptr_t code_start,
				uintptr_t code_limit,
				uintptr_t rodata_start,
				uintptr_t rodata_limit
#if USE_COHERENT_MEM
				,
				uintptr_t coh_start,
				uintptr_t coh_limit
#endif
				)
{
	VERBOSE("Trusted SRAM seen by this BL image: %p - %p\n",
		(void *) total_base, (void *) (total_base + total_size));
	mmap_add_region(total_base, total_base,
			total_size,
			MT_MEMORY | MT_RW | MT_SECURE);

	/* Re-map the code section */
	VERBOSE("Code region: %p - %p\n",
		(void *) code_start, (void *) code_limit);
	mmap_add_region(code_start, code_start,
			code_limit - code_start,
			MT_CODE | MT_SECURE);

	/* Re-map the read-only data section */
	VERBOSE("Read-only data region: %p - %p\n",
		(void *) rodata_start, (void *) rodata_limit);
	mmap_add_region(rodata_start, rodata_start,
			rodata_limit - rodata_start,
			MT_RO_DATA | MT_SECURE);

#if USE_COHERENT_MEM
	/* Re-map the coherent memory region */
	VERBOSE("Coherent region: %p - %p\n",
		(void *) coh_start, (void *) coh_limit);
	mmap_add_region(coh_start, coh_start,
			coh_limit - coh_start,
			MT_DEVICE | MT_RW | MT_SECURE);
#endif

	mmap_add_region(MAILBOX_BASE, MAILBOX_BASE,
			MAILBOX_MAX_SIZE,
			MT_MEMORY | MT_RW | MT_SECURE);

	mmap_add_region(BOARD_CFG_BASE, BOARD_CFG_BASE,
			BOARD_CFG_MAX_SIZE,
			MT_MEMORY | MT_RW | MT_SECURE);

	/* Now (re-)map the platform-specific memory regions */
	mmap_add_dynamic_region(NS_IMAGE_BASE, NS_IMAGE_BASE,
			NS_IMAGE_MAX_SIZE,
			MT_MEMORY | MT_RW | MT_NS);

	/* Map IO */
	plat_ody_add_mmio();

	/* Create the page tables */
	init_xlat_tables();
}

unsigned long plat_get_ns_image_entrypoint(void)
{
	return NS_IMAGE_ENTRY_POINT;
}

uint64_t plat_get_syscnt_freq2(void)
{
	return ODYSSEY_SYSCNT_FREQ;
}

void plat_ody_set_platform(void)
{
	__ody_platform = ody_fuse_read_range(ODY_FUSE_NUM_E_RUN_PLATFORMX(0), 3);
}

int plat_ody_get_boot_type(void)
{
	return ODY_BOOT_SPI;
}

static int ts_valid;

/* Parse dts to check if timestamp is enabled or disabled. */
static void ody_parse_timestamp(void)
{
	const void *fdt = fdt_ptr;
	const char *str;
	int offset, rc;
	int len;

	rc = fdt_check_header(fdt);
	if (rc) {
		WARN("Invalid device tree\n");
		return;
	}

	offset = fdt_path_offset(fdt, "/marvell,ebf");
	if (offset < 0) {
		WARN("FDT node not found\n");
		return;
	}

	str = fdt_getprop(fdt, offset,
			      "EBF-CONFIG-ATF-TIMESTAMP", &len);
	if (str)
		ts_valid = strtol(str, NULL, 16);

	if (ts_valid <= 0)
		ts_valid = 0;
	else
		ts_valid = 1;
}

/* Print timestamp from AP CNTPCT_EL0 timer */
static void ody_print_timestamp(void)
{
	const unsigned long USECS_IN_SEC = 1000000;
	const unsigned long USECS_IN_MIN = 60 * USECS_IN_SEC;
	const unsigned long USECS_IN_HOUR = 60 * USECS_IN_MIN;
	const unsigned long USECS_IN_DAY = 24 * USECS_IN_HOUR;

	unsigned long clock_time = read_cntpct_el0();
	unsigned long clock_rate = read_cntfrq_el0();
	unsigned long usecs = clock_time / (clock_rate / USECS_IN_SEC);

	unsigned long days = usecs / USECS_IN_DAY;

	usecs %= USECS_IN_DAY;

	unsigned long hours = usecs / USECS_IN_HOUR;

	usecs %= USECS_IN_HOUR;

	unsigned long mins = usecs / USECS_IN_MIN;

	usecs %= USECS_IN_MIN;
	unsigned long secs = usecs / USECS_IN_SEC;

	usecs %= USECS_IN_SEC;

	printf("%lud%02luh%02lum%02lu.%06lus: ",
			days, hours, mins, secs, usecs);

}

static const char * const plat_prefix_str[] = {
	"ERROR:   ", "NOTICE:  ", "WARNING: ", "INFO:    ", "VERBOSE: "};

const char *plat_log_get_prefix(unsigned int log_level)
{
	unsigned int level;


	/* Print timestamp */
	if (ts_valid)
		ody_print_timestamp();

	if (log_level < LOG_LEVEL_ERROR)
		level = LOG_LEVEL_ERROR;
	else if (log_level > LOG_LEVEL_VERBOSE)
		level = LOG_LEVEL_VERBOSE;
	else
		level = log_level;

	return plat_prefix_str[(level / 10U) - 1U];
}

#ifdef MRVL_TF_LOG_MODULE
unsigned long mrvl_tf_log_modules;

/*
 * initialize_tf_logging()
 *
 * This initializes the global state for ATF Runtime Logging from
 * device tree entries (configured by EBF).
 */
void initialize_tf_logging(void)
{
	const void *fdt = fdt_ptr;
	const char *propstr;
	int fdt_off, len;
	int32_t val32, internal_mods;

	fdt_off = fdt_path_offset(fdt, "/marvell,ebf");
	if (fdt_off < 0) {
		printf("WARNING: FDT node not found\n");
		return;
	}

	internal_mods = MRVL_TF_LOG_MODULE_BLX |
			MRVL_TF_LOG_MODULE_COMMON |
			MRVL_TF_LOG_MODULE_DRIVERS |
			MRVL_TF_LOG_MODULE_LIB |
			MRVL_TF_LOG_MODULE_PLAT |
			MRVL_TF_LOG_MODULE_SERVICES |
			MRVL_TF_LOG_MODULE_LIBTIM;

	propstr = fdt_getprop(fdt, fdt_off,
			      "EBF-CONFIG-ATF-TRACE-MODULES", &len);
	if (propstr) {
		val32 = strtol(propstr, NULL, 16);
		val32 |= internal_mods;
#ifdef MRVL_TF_LOG_SETTING_OVERRIDE
		val32 = MRVL_TF_LOG_MODULES_DEFAULT;
#endif
		if (val32) {
			mrvl_tf_log_modules = val32;
#if DEBUG
			printf("ATF trace modules: 0x%lx\n",
			       mrvl_tf_log_modules);
#endif
		}
	} else {
		/* If not explicitly set, use a default */
		val32 = MRVL_TF_LOG_MODULES_DEFAULT;
		val32 |= internal_mods;
		mrvl_tf_log_modules = val32;
		tf_log_set_max_level(MRVL_TF_LOG_LEVEL_DEFAULT);
	}

	propstr = fdt_getprop(fdt, fdt_off, "EBF-CONFIG-ATF-TRACE-LEVEL",
			      &len);
	if (propstr) {
		val32 = strtol(propstr, NULL, 16);
		if (val32 == LOG_LEVEL_NONE)
			val32 = LOG_LEVEL_NOTICE;
#ifdef MRVL_TF_LOG_SETTING_OVERRIDE
		val32 = MRVL_TF_LOG_LEVEL_DEFAULT;
#endif

		/* firmware built w/DEBUG=1 uses LOG_LEVEL_INFO */
#if DEBUG
		val32 = LOG_LEVEL_INFO;
#endif

		if (val32 % 10)
			printf("Error: invalid ATF-TRACE-LEVEL %u\n",
			       val32);
		else {
#if DEBUG
			printf("Setting max logging level to %u\n", val32);
#endif
			tf_log_set_max_level(val32);
		}
	} else {
		/* If not explicitly set, use a default */
		tf_log_set_max_level(MRVL_TF_LOG_LEVEL_DEFAULT);
	}
}
#endif // MRVL_TF_LOG_MODULE

void ody_early_platform_setup(void)
{
	ody_parse_timestamp();

#ifdef MRVL_TF_LOG_MODULE
	initialize_tf_logging();
#endif
}

/*****************************************************************************
 * plat_is_smccc_feature_available() - This function checks whether SMCCC
 *                                     feature is availabile for platform.
 * @fid: SMCCC function id
 *
 * Return SMCCC_ARCH_CALL_SUCCESS if SMCCC feature is available and
 * SMCCC_ARCH_CALL_NOT_SUPPORTED otherwise.
 *****************************************************************************/
int32_t plat_is_smccc_feature_available(u_register_t fid)
{
	switch (fid) {
	case SMCCC_ARCH_SOC_ID:
		return SMC_ARCH_CALL_SUCCESS;
	default:
		return SMC_ARCH_CALL_NOT_SUPPORTED;
	}
}

/* Defines used to retrieve Marvell SOC revision
 * This is based on JEDEC standard
 */
#define MRVL_SOC_CONT_CODE	U(0x3)
#define MRVL_SOC_IDEN_CODE	U(0x69)
#define MRVL_SOC_CONT_SHIFT	U(24)
#define MRVL_SOC_IDEN_SHIFT	U(16)


/* OcteonTx Fuse related */
#define CHIP_ID_MASK	U(0xFF)
#define CHIP_ID_SHIFT	U(0)
#define CHIP_REV_MASK	U(0xFF00)
#define CHIP_REV_SHIFT	U(8)

/* Get SOC version */
int32_t plat_get_soc_version(void)
{
	uint32_t version;
	uint64_t chip_id;

	chip_id = CSR_READ(ODY_FUS_CACHEX(0x0));

	version = ((MRVL_SOC_IDEN_CODE << MRVL_SOC_IDEN_SHIFT) |
		   (MRVL_SOC_CONT_CODE << MRVL_SOC_CONT_SHIFT) |
		   ((chip_id & CHIP_ID_MASK) >> CHIP_ID_SHIFT));

	return version;
}

/* Get SOC revision */
int32_t plat_get_soc_revision(void)
{
	uint32_t rev;

	rev = (uint32_t)CSR_READ(ODY_FUS_CACHEX(0x0));
	rev = (rev & CHIP_REV_MASK) >> CHIP_REV_SHIFT;

	return rev;
}
