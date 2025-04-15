/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef LFA_HOLDING_PEN_H
#define LFA_HOLDING_PEN_H

#include <stdbool.h>
#include <stdint.h>

bool lfa_holding_start(void);
int lfa_holding_wait(void);
void lfa_holding_release(int status);

#endif
