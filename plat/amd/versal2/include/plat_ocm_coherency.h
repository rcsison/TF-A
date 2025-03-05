/*
 * Copyright (c) 2025, Advanced Micro Devices, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef PLAT_OCM_COHERENCY_H
#define PLAT_OCM_COHERENCY_H

#if (DEBUG == 1)
uint32_t check_ocm_coherency(void);
#else
static inline uint32_t check_ocm_coherency(void)
{
	return 0;
}
#endif

#endif/*PLAT_OCM_COHERENCY_H*/
