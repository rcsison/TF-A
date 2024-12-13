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
#include <plat_ody.h>
#include <common/interrupt_props.h>
#include <drivers/arm/arm_gicv3_common.h>
#include <drivers/arm/gicv3.h>
#include <plat/common/platform.h>
#include "../drivers/arm/gic/v3/gicv3_private.h"
#include <lib/mmio.h>
#include <bl31/interrupt_mgmt.h>
#include <ody_irqs_def.h>
#include <ody-arch.h>
#include <ody-csr.h>
#include <ody-csrs-gic.h>

/* GIC-600 specific register offsets */
#define GICR_PWRR			0x24U

/* GICR_PWRR fields */
#define PWRR_RDPD_SHIFT			0
#define PWRR_RDAG_SHIFT			1
#define PWRR_RDGPD_SHIFT		2
#define PWRR_RDGPO_SHIFT		3

#define PWRR_RDPD			(1U << PWRR_RDPD_SHIFT)
#define PWRR_RDAG			(1U << PWRR_RDAG_SHIFT)
#define PWRR_RDGPD			(1U << PWRR_RDGPD_SHIFT)
#define PWRR_RDGPO			(1U << PWRR_RDGPO_SHIFT)

/*
 * Values to write to GICR_PWRR register to power redistributor
 * for operating through the core (GICR_PWRR.RDAG = 0)
 */
#define PWRR_ON				(0U << PWRR_RDPD_SHIFT)
#define PWRR_OFF			(1U << PWRR_RDPD_SHIFT)

/* Per core redistributor */
static uintptr_t rdistif_base_addrs[PLATFORM_CORE_COUNT];

static interrupt_prop_t odyssey_interrupt_props[NUM_ODY_IRQS];

static gicv3_driver_data_t odyssey_gic_data = {
	.gicd_base = ODY_GIC_BAR_E_GIC_PF_BAR0,
	.gicr_base = ODY_GICR_BASE,
	.interrupt_props = odyssey_interrupt_props,
	.interrupt_props_num = ARRAY_SIZE(odyssey_interrupt_props),
	.rdistif_num = PLATFORM_CORE_COUNT,
	.rdistif_base_addrs = rdistif_base_addrs,
};

static void ody_initialize_intr_array(interrupt_prop_t *gic_irqs)
{
	int i, idx = 0;

	/* Configure Secure Timer PPI */
	gic_irqs[idx].intr_num = SEC_TIMER_PPI_IRQ;
	gic_irqs[idx].intr_pri = PLAT_IRQ_PRI;
	gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
	gic_irqs[idx].intr_cfg = GIC_INTR_CFG_LEVEL;

	idx++;

#if SDEI_SGI_IRQS
	gic_irqs[idx].intr_num = SDEI_SGI_IRQ;
	gic_irqs[idx].intr_pri = PLAT_SDEI_NORMAL_PRI;
	gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
	gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	idx++;
#endif

#if ODY_RAS_EINJ_ENABLE
	/* Configure Secure SGI-0  */
	gic_irqs[idx].intr_num = ODY_CORE_EINJ_SGI_IRQ;
	gic_irqs[idx].intr_pri = PLAT_IRQ_PRI;
	gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
	gic_irqs[idx].intr_cfg = GIC_INTR_CFG_LEVEL;
	idx++;

	for (i = 0; i < EINJ_REQ_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = EINJ_REQ_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_IRQ_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}
#endif

	/* Core RAS SPIs */
	for (i = 0; i < RAS_CORE_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = RAS_CORE_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}

	/* MDC RAS SPIs */
	for (i = 0; i < MDC_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = MDC_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}

	/* DSS RAS SPIs */
	for (i = 0; i < DSS_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = DSS_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}

	/* SMMU RAS SPIs */
	for (i = 0; i < SMMU_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = SMMU_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}
	/* GIC RAS SPIs */
	for (i = 0; i < RAS_GIC_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = RAS_GIC_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}

	/* TAD RAS SPIs */
	for (i = 0; i < TAD_SPI_IRQS; i++, idx++) {
		gic_irqs[idx].intr_num = TAD_SPI_IRQ(i);
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}

	/* PCIE AER RAS SPIs */
	for (i = 0; i < PEMRC_AER_SPI_IRQS; i++, idx++) {
		if (!ody_pcie_aer_disabled(i)) {
			gic_irqs[idx].intr_num = PEMRC_AER_SPI_IRQ(i);
		} else {
			gic_irqs[idx].intr_num = (-1);
		}
		gic_irqs[idx].intr_pri = PLAT_RAS_PRI;
		gic_irqs[idx].intr_grp = INTR_TYPE_EL3;
		gic_irqs[idx].intr_cfg = GIC_INTR_CFG_EDGE;
	}
}

static void gicr_wait_group_not_in_transit(uintptr_t gicr_base)
{
	uint32_t pwrr;

	do {
		pwrr = mmio_read_32(gicr_base + GICR_PWRR);

	/* Check group not transitioning: RDGPD == RDGPO */
	} while (((pwrr & PWRR_RDGPD) >> PWRR_RDGPD_SHIFT) !=
		 ((pwrr & PWRR_RDGPO) >> PWRR_RDGPO_SHIFT));
}

void plat_ody_gic_redist_on(uintptr_t gicr_base)
{
	/* Wait until group not transitioning */
	gicr_wait_group_not_in_transit(gicr_base);

	do {
		/* Power on redistributor */
		mmio_write_32(gicr_base + GICR_PWRR, PWRR_ON);

		/*
		 * Wait until the power on state is reflected.
		 * If RDPD == 0 then powered on.
		 */
	} while ((mmio_read_32(gicr_base + GICR_PWRR) & PWRR_RDPD) != PWRR_ON);
}

static void plat_ody_gic_redist_probe(uintptr_t *rdistif_addrs,
				unsigned int rdistif_num,
				uintptr_t gicr_base)
{
	int proc_num, redist_idx = 0;
	uint64_t typer_val, mpidr;
	uintptr_t rdistif_base = gicr_base;

	assert(rdistif_addrs != NULL);

	/*
	 * Turn on the GIC redistibutor before probing the GICR frames.
	 * Iterate over the Redistributor frames and get the base address of each
	 * frame in the gic. Use the "Processor Number" field to index into the
	 * array.
	 */
	do {
		/* Power on GICR */
		plat_ody_gic_redist_on(rdistif_base);

		/* Read TYPER and get the redistributor base */
		typer_val = gicr_read_typer(rdistif_base);
		mpidr = mpidr_from_gicr_typer(typer_val);
		proc_num = plat_core_pos_by_mpidr(mpidr);
		assert(proc_num >= 0);

		if (proc_num >= rdistif_num) {
			VERBOSE("%s Failed %d >= rdistif_num\n", __func__, proc_num);
			break;
		}

		rdistif_addrs[proc_num] = rdistif_base;
		VERBOSE("%s Core %d GICR 0x%lx\n",
			__func__, proc_num, rdistif_base_addrs[proc_num]);

		rdistif_base += gicv3_redist_size(typer_val);
		if (++redist_idx == rdistif_num)
			break;
	/* Check for the last redistributor */
	} while ((typer_val & TYPER_LAST_BIT) == 0U);
}

void plat_ody_gic_anb_override(void)
{

}

/*
 * Initialize GIC driver related data structures
 */
void plat_ody_gic_driver_init(void)
{
	ody_initialize_intr_array(odyssey_interrupt_props);
	plat_ody_gic_redist_probe(odyssey_gic_data.rdistif_base_addrs,
				odyssey_gic_data.rdistif_num,
				odyssey_gic_data.gicr_base);
	odyssey_gic_data.gicr_base = 0ULL;
	gicv3_driver_init(&odyssey_gic_data);
	odyssey_gic_data.gicr_base = ODY_GICR_BASE;
	plat_ody_gic_anb_override();
}

/*
 * Initialize GIC from primary CPU
 */
void plat_ody_gic_init(void)
{
	gicv3_distif_init();
	gicv3_rdistif_init(plat_my_core_pos());
	gicv3_cpuif_enable(plat_my_core_pos());
}

/*
 * Helper function to enable the GIC CPU interface
 */
void plat_ody_gic_cpuif_enable(void)
{
	gicv3_cpuif_enable(plat_my_core_pos());
}

/*
 * Helper function to disable the GIC CPU interface
 */
void plat_ody_gic_cpuif_disable(void)
{
	gicv3_cpuif_disable(plat_my_core_pos());
}

/*
 * Helper function to initialize per CPU redistributor interface
 */
void plat_ody_gic_pcpu_init(void)
{
	gicv3_rdistif_init(plat_my_core_pos());
}

