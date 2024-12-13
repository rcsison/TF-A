/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_LEGACY_PM_H__
#define __ODY_LEGACY_PM_H__

/*
 * This function allow to override handlers from plat_psci_ops
 */
void plat_ody_legacy_psci_override_pm_ops(plat_psci_ops_t *pm_ops);

#endif /* __ODY_LEGACY_PM_H__ */
