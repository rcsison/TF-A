/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef SCTLR2_H
#define SCTLR2_H

#include <context.h>

#if ENABLE_FEAT_SCTLR2
void sctlr2_enable(cpu_context_t *ctx);
void sctlr2_disable(cpu_context_t *ctx);
#else
static inline void sctlr2_enable(cpu_context_t *ctx)
{
}
static inline void sctlr2_disable(cpu_context_t *ctx)
{
}
#endif /* ENABLE_FEAT_SCTLR2 */

#endif /* SCTLR2_H */
