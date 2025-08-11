/*
 * Copyright (c) 2019-2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

typedef struct dev dev_t;

extern dev_t rootdevtab;
extern dev_t fipdevtab;
extern dev_t consoledevtab;

dev_t *const devtab[] = {
	&rootdevtab,
	&fipdevtab,
	&consoledevtab,
	0
};

void devlink(void)
{
}
