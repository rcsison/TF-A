/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef D128_H
#define D128_H

#include <context.h>

#if ENABLE_FEAT_D128
void d128_enable(cpu_context_t *ctx);
void d128_disable(cpu_context_t *ctx);
#else
static inline void d128_enable(cpu_context_t *ctx)
{
}
static inline void d128_disable(cpu_context_t *ctx)
{
}
#endif /* ENABLE_FEAT_D128 */

#endif /* D128_H */
