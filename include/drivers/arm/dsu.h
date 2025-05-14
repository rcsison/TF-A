/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef DSU_H
#define DSU_H

#if defined(__aarch64__)
#include <cortex_a520.h>
#include <dsu_def.h>

/* Power Control Registers enable bit of Auxilary Control register */
#define ACTLR_EL3_PWREN_BIT            CORTEX_A520_ACTLR_EL3_PWREN_BIT

#define PMCR_N_MAX			0x1f

#define save_pmu_reg(state, reg) state->reg = read_##reg()

#define restore_pmu_reg(context, reg) write_##reg(context->reg)

typedef struct cluster_pmu_state {
	uint64_t clusterpmcr;
	uint64_t clusterpmcntenset;
	uint64_t clusterpmccntr;
	uint64_t clusterpmovsset;
	uint64_t clusterpmselr;
	uint64_t clusterpmsevtyper;
	uint64_t counter_val[PMCR_N_MAX];
	uint64_t counter_type[PMCR_N_MAX];
} cluster_pmu_state_t;

typedef struct dsu_driver_data {
	uint8_t clusterpwrdwn_pwrdn;
	uint8_t clusterpwrdwn_memret;
	uint8_t clusterpwrctlr_cachepwr;
	uint8_t clusterpwrctlr_funcret;
} dsu_driver_data_t;

static inline unsigned int read_cluster_eventctr_num(void)
{
	return ((read_clusterpmcr() >> CLUSTERPMCR_N_SHIFT) &
			CLUSTERPMCR_N_MASK);
}

static const dsu_driver_data_t default_dsu_data __unused = {
       .clusterpwrdwn_pwrdn = false,
       .clusterpwrdwn_memret = false,
       .clusterpwrctlr_cachepwr = CLUSTERPWRCTLR_CACHEPWR_RESET,
       .clusterpwrctlr_funcret = CLUSTERPWRCTLR_FUNCRET_RESET
};

void save_dsu_pmu_state(cluster_pmu_state_t *cluster_pmu_context);

void restore_dsu_pmu_state(cluster_pmu_state_t *cluster_pmu_context);

void cluster_on_dsu_pmu_context_restore(void);

void cluster_off_dsu_pmu_context_save(void);

#if USE_DSU_DRIVER
void dsu_driver_init(const dsu_driver_data_t *data);
#else
static inline void dsu_driver_init(const dsu_driver_data_t *data)
{
}
#endif /* USE_DSU_DRIVER */
#endif
#endif /* DSU_H */
