/*
 * Copyright (c) 2017-2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef AMU_H
#define AMU_H

#include <stdbool.h>
#include <stdint.h>

#include <context.h>

#include <platform_def.h>

#if ENABLE_FEAT_AMU
#if __aarch64__
void amu_enable(cpu_context_t *ctx);
void amu_init_el3(unsigned int core_pos);
void amu_init_el2_unused(void);
void amu_enable_per_world(per_world_context_t *per_world_ctx);
#else
void amu_enable(bool el2_unused);
#endif /* __aarch64__ */

#else
#if __aarch64__
void amu_enable(cpu_context_t *ctx)
{
}
void amu_init_el3(unsigned int core_pos)
{
}
void amu_init_el2_unused(void)
{
}
void amu_enable_per_world(per_world_context_t *per_world_ctx)
{
}
#else
static inline void amu_enable(bool el2_unused)
{
}
#endif /*__aarch64__ */
#endif /* ENABLE_FEAT_AMU */

extern uint16_t plat_amu_aux_enables[PLATFORM_CORE_COUNT];

#define CTX_AMU_GRP0_ALL		U(4)
#define CTX_AMU_GRP1_ALL		U(16)

typedef struct amu_regs {
	uint64_t grp0[CTX_AMU_GRP0_ALL];
#if ENABLE_AMU_AUXILIARY_COUNTERS
	uint64_t grp1[CTX_AMU_GRP1_ALL];
#endif
} amu_regs_t;


#define read_amu_grp0_ctx_reg(ctx, index)		((ctx)->grp0[index])
#define write_amu_grp0_ctx_reg(ctx, index, val)		(((ctx)->grp0[index]) = val)

#if ENABLE_AMU_AUXILIARY_COUNTERS
#define get_amu_aux_enables(index)			plat_amu_aux_enables[index]
#define read_amu_grp1_ctx_reg(ctx, index)		((ctx)->grp1[index])
#define write_amu_grp1_ctx_reg(ctx, index, val)		(((ctx)->grp1[index]) = val)
#else
/* 0, but consume the variable */
#define get_amu_aux_enables(index)			(index - index)
#define read_amu_grp1_ctx_reg(ctx, index)		ULL(0)
#define write_amu_grp1_ctx_reg(ctx, index, val)
#endif /* ENABLE_AMU_AUXILIARY_COUNTERS */
#endif /* AMU_H */
