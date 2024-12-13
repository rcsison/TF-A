/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __PLAT_ODY_H__
#define __PLAT_ODY_H__
#include <lib/xlat_tables/xlat_tables_v2.h>
#include <ody_debug.h>

#define set_bit(reg, bit) reg |= (1ULL<<(bit))
#define unset_bit(reg, bit) reg &= ~(1ULL<<(bit))

#define ROUND_DOWN(val, align)  ((val) / (align) * (align))
#define ROUND_UP(val, align)    (((val) + (align) - 1) / (align) * (align))

/* Console functions */

void __init odyssey_console_boot_init(void);
void odyssey_console_boot_end(void);
void odyssey_console_runtime_init(void);
void odyssey_console_runtime_end(void);

/* MMU functions */
void odyssey_setup_page_tables(uintptr_t total_base,
				size_t total_size,
				uintptr_t code_start,
				uintptr_t code_limit,
				uintptr_t rodata_start,
				uintptr_t rodata_limit);
void add_map_record(unsigned long addr, unsigned long size, unsigned int attr);

/* IO storage functions */
void plat_odyssey_io_setup(int image_id);
int plat_ody_get_boot_type(void);

/* SAM ASC functions */
void ody_init_sam_asc(void);
void init_ccs_region_map(void);
void dump_ccs_region_config(void);

/* Platform defined functions */
mmap_region_t *plat_ody_get_mmap(void);

#ifdef MRVL_TF_LOG_MODULE
void initialize_tf_logging(void);
#endif // MRVL_TF_LOG_MODULE

void ody_early_platform_setup(void);
struct ecam_probe_callback *ody_plat_get_ecam_probes(void);
struct ecam_init_callback *ody_plat_get_ecam_inits(void);
void plat_ody_add_mmio(void);

void plat_ody_cpu_setup(void);
void llc_flush(void);
void plat_ody_set_platform(void);
void ody_configure_pem_ep_security(int pem, int secure);
void plat_ody_setup(void);
void plat_pwrc_setup(void);
void ody_configure_dssreg_security(void);

extern void *fdt_ptr;
#endif
