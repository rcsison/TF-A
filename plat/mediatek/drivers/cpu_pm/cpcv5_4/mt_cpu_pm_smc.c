/*
 * Copyright (c) 2025, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <lib/spinlock.h>

#include "mt_cpu_pm.h"
#include "mt_cpu_pm_cpc.h"
#include "mt_cpu_pm_smc.h"
#include "mt_lp_irqremain.h"

/*
 * The locker must use the bakery locker when cache turn off.
 * Using spin_lock will has better performance.
 */
#ifdef MT_CPU_PM_USING_BAKERY_LOCK
DEFINE_BAKERY_LOCK(mt_cpu_pm_smc_lock);
#define plat_cpu_pm_smc_lock_init() bakery_lock_init(&mt_cpu_pm_smc_lock)
#define plat_cpu_pm_smc_lock() bakery_lock_get(&mt_cpu_pm_smc_lock)
#define plat_cpu_pm_smc_unlock() bakery_lock_release(&mt_cpu_pm_smc_lock)
#else
spinlock_t mt_cpu_pm_smc_lock;
#define plat_cpu_pm_smc_lock_init()
#define plat_cpu_pm_smc_lock() spin_lock(&mt_cpu_pm_smc_lock)
#define plat_cpu_pm_smc_unlock() spin_unlock(&mt_cpu_pm_smc_lock)
#endif /* MT_CPU_PM_USING_BAKERY_LOCK */

void cpupm_smc_init(void)
{
	plat_cpu_pm_smc_lock_init();
}
