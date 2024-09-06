/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef CONTEXT_COMMON_H
#define CONTEXT_COMMON_H

#ifndef __ASSEMBLER__

#if ENABLE_FEAT_D128
    typedef uint128_t sysreg128_t;
#else
    typedef uint64_t sysreg128_t;
#endif

#endif /* __ASSEMBLER__ */

#endif /* CONTEXT_COMMON_H */
