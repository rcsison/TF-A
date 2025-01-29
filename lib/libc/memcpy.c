/*
 * Copyright (c) 2013-2025, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stddef.h>
#include <string.h>
#include <arch_features.h>

void *memcpy(void *dst, const void *src, size_t len)
{
	if (is_feat_mops_supported()) {
		memcpy_mops(dst, src, len);
	} else {
		const char *s = src;
		char *d = dst;

		while (len--)
			*d++ = *s++;
	}
	return dst;
}
