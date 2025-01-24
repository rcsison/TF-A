/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:	BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <arch_helpers.h>
#include <assert.h>
#include <bl_common.h>
#include <context.h>
#include <lib/el3_runtime/context_mgmt.h>
#include <debug.h>
#include <mmio.h>
#include <plat/common/platform.h>
#include <platform_def.h>
#include <lib/psci/psci.h>
#include <ody_pwrc.h>
#include <plat_board_cfg.h>
#include <ody_gpio.h>
#include <ody_gic.h>
#include <plat_dram.h>
#include <plat_ody.h>
#include <drivers/delay_timer.h>
#include <ody_legacy_pm.h>
#include <ody-arch.h>
#include <ody_def.h>
#include <ody_utils.h>

#include "ody-csr-plat.h"
#include "ody-csrs-rst.h"

#pragma weak plat_ody_legacy_psci_override_pm_ops

static void ody_signal_shutdown(int shutdown_gpio)
{
	volatile int loop;

	/* Assert GPIO to signal shutdown to BMC */
	gpio_set_out(shutdown_gpio);
	loop = 0xFFFF;
	while (loop--) {
	};
	gpio_clr_out(shutdown_gpio);
	loop = 0xFFFF;
	while (loop--) {
	};
	gpio_set_out(shutdown_gpio);
}

static void ody_legacy_power_domain_on_finish_common(const psci_power_state_t *target_state)
{
	assert(target_state->pwr_domain_state[MPIDR_AFFLVL0] ==
					ODY_STATE_OFF);
}


/*******************************************************************************
 * FVP handler called when a CPU is about to enter standby.
 ******************************************************************************/
static void ody_legacy_cpu_standby(plat_local_state_t cpu_state)
{

	assert(cpu_state == ODY_STATE_RET);

	/*
	 * Enter standby state
	 * dsb is good practice before using wfi to enter low power states
	 */
	dsb();
	wfi();
}

/*******************************************************************************
 * FVP handler called when a power domain is about to be turned on. The
 * mpidr determines the CPU to be turned on.
 ******************************************************************************/
static int ody_legacy_pwr_domain_on(u_register_t mpidr)
{
	int rc = PSCI_E_SUCCESS;

	ody_legacy_pwrc_write_pponr(mpidr);
	return rc;
}

__dead2 static void ody_legacy_pwr_domain_off_wfi(const psci_power_state_t *target_state)
{
	int idx = (int) plat_my_core_pos();

	ody_legacy_pwrc_cpu_off(idx);
	psci_power_down_wfi();

	/* function does not returns */
	while (1)
		;
}

/*******************************************************************************
 * FVP handler called when a power domain is about to be turned off. The
 * target_state encodes the power state that each level should transition to.
 ******************************************************************************/
static void ody_legacy_pwr_domain_off(const psci_power_state_t *target_state)
{
	assert(target_state->pwr_domain_state[MPIDR_AFFLVL0] ==
					ODY_STATE_OFF);
	/*
	 * If execution reaches this stage then this power domain will be
	 * suspended. Prevent interrupts from spuriously waking up this cpu.
	 */
	plat_ody_gic_cpuif_disable();
}

/*******************************************************************************
 * FVP handler called when a power domain is about to be suspended. The
 * target_state encodes the power state that each level should transition to.
 ******************************************************************************/
static void ody_legacy_pwr_domain_suspend(const psci_power_state_t *target_state)
{
	/*
	 * FVP has retention only at cpu level. Just return
	 * as nothing is to be done for retention.
	 */
	if (target_state->pwr_domain_state[MPIDR_AFFLVL0] ==
					ODY_STATE_RET)
		return;

	assert(target_state->pwr_domain_state[MPIDR_AFFLVL0] ==
					ODY_STATE_OFF);

	/* Prevent interrupts from spuriously waking up this cpu */
	plat_ody_gic_cpuif_disable();
}

/*******************************************************************************
 * FVP handler called when a power domain has just been powered on after
 * being turned off earlier. The target_state encodes the low power state that
 * each level has woken up from.
 ******************************************************************************/
static void ody_legacy_pwr_domain_on_finish(const psci_power_state_t *target_state)
{
	ody_legacy_power_domain_on_finish_common(target_state);

	/* Enable the gic cpu interface */
	plat_ody_gic_pcpu_init();

	/* Program the gic per-cpu distributor or re-distributor interface */
	plat_ody_gic_cpuif_enable();

	/* Setup platform quirks for secondary cores */
	plat_ody_cpu_setup();
}

/*******************************************************************************
 * FVP handler called when a power domain has just been powered on after
 * having been suspended earlier. The target_state encodes the low power state
 * that each level has woken up from.
 * TODO: At the moment we reuse the on finisher and reinitialize the secure
 * context. Need to implement a separate suspend finisher.
 ******************************************************************************/
static void ody_legacy_pwr_domain_suspend_finish(const psci_power_state_t *target_state)
{
	/*
	 * Nothing to be done on waking up from retention from CPU level.
	 */
	if (target_state->pwr_domain_state[MPIDR_AFFLVL0] ==
					ODY_STATE_RET)
		return;

	ody_legacy_power_domain_on_finish_common(target_state);

	/* Enable the gic cpu interface */
	plat_ody_gic_cpuif_enable();
}

/*******************************************************************************
 * FVP handlers to shutdown/reboot the system
 ******************************************************************************/
static void __dead2 ody_legacy_system_off(void)
{
	int idx = (int) plat_my_core_pos();

	/* Prevent interrupts from spuriously waking up this cpu */
	plat_ody_gic_cpuif_disable();

	/* Power off others */
	ody_power_off_other_cpus(idx);

	/* Signal Shutdown to BMC */
	if (plat_ody_bcfg->bcfg.gpio_shutdown_ctl_out >= 0)
		ody_signal_shutdown(plat_ody_bcfg->bcfg.gpio_shutdown_ctl_out);

	/* Power off self */
	ody_legacy_pwrc_cpu_off(idx);
	psci_power_down_wfi();

	ERROR("power off failed.\n");

	/* Should never reach it */
	panic();
}

static void __dead2 ody_legacy_system_reset(void)
{
	union ody_rst_cold_domain_w1s rst_chip;

	udelay(10);
	dcsw_op_all(DCCISW);
	llc_flush();

	__asm__ volatile("ic iallu\n"
			 "isb\n");

	/* Software-initiated cold domain reset */
	rst_chip.s.soft_rst = 1;
	ody_write64(ODY_RST_COLD_DOMAIN_W1S, rst_chip.u);
	while (rst_chip.s.soft_rst)
		rst_chip.u = ody_read64(ODY_RST_COLD_DOMAIN_W1S);

	/* Should not reach here */
	panic();
}

/*******************************************************************************
 * ARM standard platform handler called to check the validity of the power state
 * parameter.
 ******************************************************************************/
static int ody_legacy_validate_power_state(unsigned int power_state,
			    psci_power_state_t *req_state)
{
	int pstate = psci_get_pstate_type(power_state);
	int pwr_lvl = psci_get_pstate_pwrlvl(power_state);
	int i;

	assert(req_state);

	if (pwr_lvl > PLAT_MAX_PWR_LVL)
		return PSCI_E_INVALID_PARAMS;

	/* Sanity check the requested state */
	if (pstate == PSTATE_TYPE_STANDBY) {
		/*
		 * It's possible to enter standby only on power level 0
		 * Ignore any other power level.
		 */
		if (pwr_lvl != MPIDR_AFFLVL0)
			return PSCI_E_INVALID_PARAMS;

		req_state->pwr_domain_state[MPIDR_AFFLVL0] =
					ODY_STATE_RET;
	} else {
		for (i = MPIDR_AFFLVL0; i <= pwr_lvl; i++)
			req_state->pwr_domain_state[i] =
					ODY_STATE_OFF;
	}

	/*
	 * We expect the 'state id' to be zero.
	 */
	if (psci_get_pstate_id(power_state))
		return PSCI_E_INVALID_PARAMS;

	return PSCI_E_SUCCESS;
}

/*******************************************************************************
 * ARM standard platform handler called to check the validity of the non secure
 * entrypoint.
 ******************************************************************************/
static int ody_legacy_validate_ns_entrypoint(uintptr_t entrypoint)
{
	uint64_t dram_end = 0;

	dram_end = ody_dram_size();

	/*
	 * Check if the non secure entrypoint lies within the non
	 * secure DRAM.
	 */
	if ((entrypoint >= NS_IMAGE_BASE) && (entrypoint < (dram_end - 1)))
		return PSCI_E_SUCCESS;

	return PSCI_E_INVALID_ADDRESS;
}

/*******************************************************************************
 * Export the platform handlers via plat_ody_legacy_psci_pm_ops. The ARM Standard
 * platform layer will take care of registering the handlers with PSCI.
 ******************************************************************************/
plat_psci_ops_t plat_ody_legacy_psci_pm_ops = {
	.cpu_standby = ody_legacy_cpu_standby,
	.pwr_domain_on = ody_legacy_pwr_domain_on,
	.pwr_domain_off = ody_legacy_pwr_domain_off,
	.pwr_domain_pwr_down = ody_legacy_pwr_domain_off_wfi,
	.pwr_domain_suspend = ody_legacy_pwr_domain_suspend,
	.pwr_domain_on_finish = ody_legacy_pwr_domain_on_finish,
	.pwr_domain_suspend_finish = ody_legacy_pwr_domain_suspend_finish,
	.system_off = ody_legacy_system_off,
	.system_reset = ody_legacy_system_reset,
	.validate_power_state = ody_legacy_validate_power_state,
	.validate_ns_entrypoint = ody_legacy_validate_ns_entrypoint
};

/*******************************************************************************
 * Private function to program the mailbox for a cpu before it is released
 * from reset. This function assumes that the Trusted mail box base is within
 * the ARM_SHARED_RAM region
 ******************************************************************************/
static void ody_legacy_program_trusted_mailbox(uintptr_t address)
{
	uintptr_t *mailbox = (void *) MAILBOX_BASE;

	*mailbox = address;
}

void plat_ody_legacy_psci_override_pm_ops(plat_psci_ops_t *pm_ops)
{
	// Default behavior is no override
}

int ody_legacy_setup_psci_ops(uintptr_t sec_entrypoint,
				const plat_psci_ops_t **psci_ops)
{

	*psci_ops = &plat_ody_legacy_psci_pm_ops;
	plat_ody_legacy_psci_override_pm_ops(&plat_ody_legacy_psci_pm_ops);

	/* Setup mailbox with entry point. */
	ody_legacy_program_trusted_mailbox(sec_entrypoint);

	return 0;
}
