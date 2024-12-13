
/*
 * Copyright (c) 2023 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __IO_XCP_H__
#define __IO_XCP_H__

struct io_dev_connector;

int register_io_dev_xcp(const struct io_dev_connector **dev_con);

#endif /* __IO_XCP_H__ */
