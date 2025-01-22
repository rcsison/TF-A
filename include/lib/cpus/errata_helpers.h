/*
 * Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef ERRATA_HELPERS_H
#define ERRATA_HELPERS_H

#ifndef __ASSEMBLER__
#include <lib/cassert.h>
#include <lib/cpus/errata.h>

#if ERRATA_A75_764081
bool errata_a75_764081_applies(void);
#else
static inline bool errata_a75_764081_applies(void)
{
       return false;
}
#endif

#if ERRATA_A520_2938996 || ERRATA_X4_2726228
unsigned int check_if_affected_core(void);
#endif

#define ERRATA_ICH_VMCR_EL2               \
              (ERRATA_A710_3701772 ||     \
              ERRATA_A715_3699560  ||     \
              ERRATA_A720_3699561  ||     \
              ERRATA_A720_AE_3699562 ||   \
              ERRATA_A725_3699564  ||     \
              ERRATA_X2_3701772    ||     \
              ERRATA_X3_3701769    ||     \
              ERRATA_X4_3701758    ||     \
              ERRATA_X925_3701747  ||     \
              ERRATA_N2_3701773    ||     \
              ERRATA_N3_3699563    ||     \
              ERRATA_V3_3701767)

#if ERRATA_ICH_VMCR_EL2
bool errata_ich_vmcr_el2_applies(void);
#else
static inline bool errata_ich_vmcr_el2_applies(void)
{
       return false;
}
#endif


#endif /* __ASSEMBLER__ */

#endif /* ERRATA_HELPERS_H */
