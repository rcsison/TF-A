/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef THE_H
#define THE_H

#include <context.h>

#if ENABLE_FEAT_THE
void the_enable(cpu_context_t *ctx);
void the_disable(cpu_context_t *ctx);
#else
static inline void the_enable(cpu_context_t *ctx)
{
}
static inline void the_disable(cpu_context_t *ctx)
{
}
#endif /* ENABLE_FEAT_THE */

#endif /* THE_H */
