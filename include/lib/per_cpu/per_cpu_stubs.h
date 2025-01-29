/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PER_CPU_STUBS_H
#define PER_CPU_STUBS_H

#include <plat/common/platform.h>

/*******************************************************************************
 * per-cpu definer and accessor interfaces
 ******************************************************************************/

/* Declare a per-cpu object */
#define DECLARE_PER_CPU(TYPE, NAME)				\
	extern TYPE NAME[PLATFORM_CORE_COUNT]

/* Define a per-cpu object */
#define DEFINE_PER_CPU(TYPE, NAME)				\
	TYPE NAME[PLATFORM_CORE_COUNT]

/* Get a pointer to a per-cpu object for a given CPU */
#define FOR_CPU_PTR(NAME, CPU)					\
	(&(NAME)[CPU])

/* Get a per-cpu object value for a given CPU */
#define FOR_CPU(NAME, CPU)					\
	(*FOR_CPU_PTR(NAME, CPU))

/* Get a pointer to a per-cpu object for the current CPU */
#define THIS_CPU_PTR(NAME)					\
	({							\
		uintptr_t core_pos = plat_my_core_pos();	\
		&(NAME)[core_pos];				\
	})

/* Get a per-cpu object value for a given current CPU */
#define THIS_CPU(NAME)						\
	(*THIS_CPU_PTR(NAME))

#endif /* PER_CPU_STUBS_H */
