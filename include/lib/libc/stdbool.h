/*
 * Copyright (c) 2018-2020, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef STDBOOL_H
#define STDBOOL_H

#define bool	_Bool

#define true	(0U == 0U)
#define false	(0U == 1U)

#define __bool_true_false_are_defined	1

#endif /* STDBOOL_H */
