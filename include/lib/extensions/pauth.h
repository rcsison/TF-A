/*
 * Copyright (c) 2019-2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PAUTH_H
#define PAUTH_H

/*******************************************************************************
 * ARMv8.3-PAuth support functions
 ******************************************************************************/

#if ENABLE_PAUTH
void pauth_disable_el1(void);
void pauth_disable_el3(void);
void enable_pauth_el2(void);
#else
static inline void pauth_disable_el1(void)
{
}
static inline void pauth_disable_el3(void)
{
}
static inline void enable_pauth_el2(void)
{
}
#endif

#endif /* PAUTH_H */
