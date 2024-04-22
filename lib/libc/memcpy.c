/*
 * Copyright (c) 2013-2019, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stddef.h>
#include <string.h>

void *memcpy(void *dst, const void *src, size_t len)
{
	const char *s = src;
	char *d = dst;
	size_t remaining_len = len;

	while (remaining_len-- != 0U)
		*d++ = *s++;

	return dst;
}
