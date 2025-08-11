/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>

#include "blobs.h"
#include "dev.h"

#include <lib/debugfs.h>
#include <lib/xlat_tables/xlat_tables_v2.h>

static chan_t *consolemount(chan_t *c, const char *spec)
{
	return attach('C', 0);
}

static int consolegen(chan_t *c, const dirtab_t *tab, int ntab, int n, dir_t *dir)
{
	static const char console_name[] = "console";

	make_dir_entry(c, dir, console_name, 0, n, O_RDWR);

	return 1;
}

static int consolewalk(chan_t *c, const char *name)
{
	return devwalk(c, name, NULL, 0, consolegen);
}

static int consoleread(chan_t *c, void *buf, int n)
{

	if ((buf == NULL) || (n < 0) || (n > PAGE_SIZE_4KB)) {
		return -1;
	}

	#if ENABLE_CONSOLE_GETC

	for (int i = 0; i < n; ++i) {
		int ret = console_getc();
		/* Return error code back or just number of bytes read? */
		if (ret < 0) {
			return i;
		}
		((char *)buf)[i] = ret;
	}

	return n;

	#else
	return 0;
	#endif

}

static int consolewrite(chan_t *c, void *buf, int n)
{
	/* Channel can be null because this is just printing to the current console? */
	if ((buf == NULL) || (n < 0)) {
		return -1;
	}

	for (int i = 0; i < n; ++i) {
		console_putc(((char *)buf)[i]);
	}

	return n;
}

const dev_t consoledevtab = {
	.id = 'C',
	.stat = deverrstat,
	.clone = devclone,
	.attach = devattach,
	.walk = consolewalk,
	.read = consoleread,
	.write = consolewrite,
	.mount = consolemount,
	.seek = deverrseek
};
