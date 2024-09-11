/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef TSP_EL1_CONTEXT_H
#define TSP_EL1_CONTEXT_H

#define TSP_CORRUPT_EL1_CTX_REGS        1

/* Function Prototypes */
#if VALIDATE_EL1_CTX
void modify_el1_ctx_regs(void);
void restore_el1_ctx_regs(void);
#else
static inline void modify_el1_ctx_regs(void) {}
static inline void restore_el1_ctx_regs(void) {}
#endif /* VALIDATE_EL1_CTX */

#endif /* TSP_EL1_CONTEXT_H */
