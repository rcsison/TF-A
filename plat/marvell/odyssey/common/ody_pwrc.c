/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <bakery_lock.h>
#include <mmio.h>
#include <plat/common/platform.h>
#include <neoverse_v2.h>
#include <plat_ody.h>
#include <plat_ody_config.h>
#include <context.h>
#include <platform_def.h>
#include <arch_helpers.h>
#include <debug.h>
#include <drivers/delay_timer.h>
#include <ody_pwrc.h>
#include <ody_helpers.h>

#include <ody-arch.h>
#include <ody-csr.h>
#include "ody-csrs-rst.h"
#include "ody-csrs-dsuub.h"

void ody_legacy_pwrc_write_pponr(unsigned long mpidr)
{
	int loop;
	unsigned long ody_core_id = (unsigned long)(plat_core_pos_by_mpidr
					((u_register_t)mpidr));

	ody_dsuubx_cluster_ppu_pwpr_t cluster_pwpr;
	ody_dsuubx_core_ppu_pwpr_t core_pwpr;
	ody_dsuubx_cluster_ppu_pwsr_t cluster_pwsr;
	ody_dsuubx_core_ppu_pwsr_t core_pwsr;

	if (ody_is_platform(PLATFORM_EMULATOR))
		printf("Turning core%ld on\n", ody_core_id);

	/* Set RVBARADDR with entry point */
	plat_ody_set_secondary_cpu_jump_addr(ody_core_id,
			(uint64_t)plat_secondary_cold_boot_setup);
	/* Power up the cluster */
	cluster_pwpr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id));
	cluster_pwpr.s.pwr_policy = 0x8; /* ON. Logic on with RAM on, cluster is functional */
	cluster_pwpr.s.op_policy = 0x7; /* OPMODE_07: ALL_SLICE_FULL_RAM_ON */
	CSR_WRITE(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id), cluster_pwpr.u);

	if (ody_is_platform(PLATFORM_ASIM)) {
		/* Poll on core PPU_PWSR register until the value matches the PWPR */
		loop = 1000000;
		while (loop) {
			cluster_pwpr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id));
			cluster_pwsr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWSR(ody_core_id));
			if (cluster_pwsr.u == cluster_pwpr.u)
				break;
			udelay(1);
			loop--;
		}
		if (!loop) {
			WARN("%s: Failed to match PWSR with PWPR cluster_pwsr.u 0x%x\n",
				__func__, cluster_pwsr.u);
			return;
		}
	}

	/* Power up the core */
	core_pwpr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id));
	core_pwpr.s.pwr_policy = 0x8; /* ON. Logic on with RAM on, cluster is functional */
	CSR_WRITE(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id), core_pwpr.u);

	if (ody_is_platform(PLATFORM_ASIM)) {
		/* Poll on core PPU_PWSR register until the value matches the PWPR */
		loop = 1000000;
		while (loop) {
			core_pwsr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWSR(ody_core_id));
			core_pwpr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id));
			if (core_pwsr.u == core_pwpr.u)
				break;
			udelay(1);
			loop--;
		}
		if (!loop) {
			WARN("%s: Failed to match PWSR with PWPR core_pwsr.u 0x%x\n",
				__func__, core_pwsr.u);
			return;
		}
	}
}

void ody_legacy_pwrc_cpu_off(int ody_core_id)
{
	int loop;
	uint64_t cpupwrctlr_el1;
	ody_dsuubx_cluster_ppu_pwpr_t cluster_pwpr;
	ody_dsuubx_core_ppu_pwpr_t core_pwpr;
	ody_dsuubx_cluster_ppu_pwsr_t cluster_pwsr;
	ody_dsuubx_core_ppu_pwsr_t core_pwsr;

	if (ody_is_platform(PLATFORM_EMULATOR))
		printf("Turning core%d off\n", ody_core_id);

	cpupwrctlr_el1 = read_cpupwrctlr_el1();
	set_bit(cpupwrctlr_el1, 0);
	write_cpupwrctlr_el1(cpupwrctlr_el1);
	cpupwrctlr_el1 = read_cpupwrctlr_el1();

	cluster_pwpr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id));
	cluster_pwpr.s.pwr_policy = 0x0; /* OFF */
	CSR_WRITE(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id), cluster_pwpr.u);

	if (ody_is_platform(PLATFORM_ASIM)) {
		loop = 1000000;
		while (loop) {
			cluster_pwpr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id));
			cluster_pwsr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWSR(ody_core_id));

			if (cluster_pwsr.u == cluster_pwpr.u)
				break;
			udelay(1);
			loop--;
		}
		if (!loop) {
			WARN("%s: Failed to match PWSR with PWPR cluster_pwsr.u 0x%x\n",
				__func__, cluster_pwsr.u);
			return;
		}
	}

	/* Set the policy mode to OFF for the core/cluster */
	core_pwpr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id));
	core_pwpr.s.pwr_policy = 0x0; /* OFF */
	CSR_WRITE(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id), core_pwpr.u);

	if (ody_is_platform(PLATFORM_ASIM)) {
		loop = 1000000;
		while (loop) {
			core_pwsr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWSR(ody_core_id));
			core_pwpr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id));
			if (core_pwsr.u == core_pwpr.u)
				break;
			udelay(1);
			loop--;
		}
		if (!loop) {
			WARN("%s: Failed to match PWSR with PWPR core_pwsr.u 0x%x\n",
				__func__, core_pwsr.u);
			return;
		}
	}
}

/* Nothing else to do here apart from initializing the lock */
void ody_legacy_pwrc_setup(void)
{
}

void ody_power_off_other_cpus(int running_core_id)
{
	uint64_t core_cnt = 0, idx, ody_core_id;
	uint64_t rst_ap_available;
	int loop;
	ody_dsuubx_cluster_ppu_pwpr_t cluster_pwpr;
	ody_dsuubx_core_ppu_pwpr_t core_pwpr;
	ody_dsuubx_cluster_ppu_pwsr_t cluster_pwsr;
	ody_dsuubx_core_ppu_pwsr_t core_pwsr;

	/* Core count from RST block core present register */
	for (idx = 0; idx < 2; idx++) {
		rst_ap_available = CSR_READ(ODY_RST_AP_AVAILABLEX(idx));
		while (rst_ap_available) {
			rst_ap_available &= (rst_ap_available - 1);
			core_cnt++;
		}
	}

	for (ody_core_id = 0; ody_core_id < core_cnt; ++ody_core_id) {

		if (ody_core_id == running_core_id)
			continue;

		cluster_pwpr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id));
		cluster_pwpr.s.pwr_policy = 0x0; /* OFF */
		CSR_WRITE(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id), cluster_pwpr.u);

		if (ody_is_platform(PLATFORM_ASIM)) {
			loop = 1000000;
			while (loop) {
				cluster_pwpr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWPR(ody_core_id));
				cluster_pwsr.u = CSR_READ(ODY_DSUUBX_CLUSTER_PPU_PWSR(ody_core_id));

				if (cluster_pwsr.u == cluster_pwpr.u)
					break;
				udelay(1);
				loop--;
			}
			if (!loop) {
				WARN("%s: Failed to match PWSR with PWPR cluster_pwsr.u 0x%x\n",
						__func__, cluster_pwsr.u);
				return;
			}
		}

		/* Set the policy mode to OFF for the core/cluster */
		core_pwpr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id));
		core_pwpr.s.pwr_policy = 0x0; /* OFF */
		CSR_WRITE(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id), core_pwpr.u);

		if (ody_is_platform(PLATFORM_ASIM)) {
			loop = 1000000;
			while (loop) {
				core_pwsr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWSR(ody_core_id));
				core_pwpr.u = CSR_READ(ODY_DSUUBX_CORE_PPU_PWPR(ody_core_id));
				if (core_pwsr.u == core_pwpr.u)
					break;
				udelay(1);
				loop--;
			}
			if (!loop) {
				WARN("%s: Failed to match PWSR with PWPR core_pwsr.u 0x%x\n",
						__func__, core_pwsr.u);
				return;
			}
		}
	}
}
