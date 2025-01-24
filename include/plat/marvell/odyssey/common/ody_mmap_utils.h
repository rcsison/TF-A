/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_MMAP_UTILS_H__
#define __ODY_MMAP_UTILS_H__

void ody_init_mmap_lock(void);

#if PLAT_XLAT_TABLES_DYNAMIC
int ody_mmap_add_dynamic_region_with_sync(unsigned long long base_pa,
			uintptr_t base_va, size_t size, unsigned int attr);
int ody_mmap_remove_dynamic_region_with_sync(uintptr_t base_va,
							size_t size);
int ody_xlat_change_mem_attributes(uintptr_t base_va, size_t size,
			uint32_t attr, uint32_t *old_attr);
#endif /* PLAT_XLAT_TABLES_DYNAMIC */

#endif /* __ODY_MMAP_UTILS_H__ */
