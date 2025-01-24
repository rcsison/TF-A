/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_GIC_H__
#define __ODY_GIC_H__

#include <ody_irqs_def.h>

/*
 * It is number of all interrupts configured in GIC.
 * Every GIC interrupt has to be defined in interrupt_array.
 */
#define NUMBER_OF_GIC_INTERRUPTS (1 \
				+ GPIO_SPI_IRQS \
				+ GTI_CWD_SPI_IRQS \
				+ MDC_SPI_IRQS \
				+ DSS_SPI_IRQS \
				+ TAD_SPI_IRQS \
				+ SDEI_SGI_IRQS \
				+ RAS_CORE_SPI_IRQS \
				)


void plat_ody_gic_driver_init(void);
void plat_ody_gic_init(void);
void plat_ody_gic_pcpu_init(void);
void plat_ody_gic_cpuif_enable(void);
void plat_ody_gic_cpuif_disable(void);

#endif /* __ODY_GIC_H__ */
