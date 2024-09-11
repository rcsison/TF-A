/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef TSP_EL1_CONTEXT_H
#define TSP_EL1_CONTEXT_H

/* Function Prototypes */
void modify_el1_ctx_regs(void);
void restore_el1_ctx_regs(void);

#endif /* TSP_EL1_CONTEXT_H */
