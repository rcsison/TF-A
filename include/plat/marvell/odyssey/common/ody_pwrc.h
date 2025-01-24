/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_PWRC_H__
#define __ODY_PWRC_H__

#include <lib/psci/psci.h>

#ifndef __ASSEMBLER__

/*******************************************************************************
 * Function & variable prototypes
 ******************************************************************************/
void ody_legacy_pwrc_write_pponr(unsigned long);
void ody_legacy_pwrc_cpu_off(int idx);
void ody_legacy_pwrc_setup(void);
int ody_legacy_setup_psci_ops(uintptr_t sec_entrypoint,
			       const plat_psci_ops_t **psci_ops);

void ody_power_off_other_cpus(int running_core_id);

#endif /* __ASSEMBLER__ */

#endif /* __ODY_PWRC_H__ */
