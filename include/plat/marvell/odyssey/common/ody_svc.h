/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __ODY_SVC_H__
#define __ODY_SVC_H__

/* SMC function IDs for Standard Service queries */

#define ODY_SVC_CALL_COUNT	0xc200ff00
#define ODY_SVC_UID	0xc200ff01

#define ODY_SVC_VERSION	0xc200ff03

/* x1 - node number */
#define ODY_DRAM_SIZE		0xc2000301

#define ODY_NUM_CALLS		4

/*
 * Standard SMC responses
 * To signal correct status SMC_OK is used
 */
#define ODY_SMC_PENDING		0x1
#define ODY_SMC_FAIL		0x2

/* API that allows to define family specific SMC CALLS */
uintptr_t plat_ody_svc_smc_handler(uint32_t smc_fid,
					u_register_t x1,
					u_register_t x2,
					u_register_t x3,
					u_register_t x4,
					void *cookie,
					void *handle,
					u_register_t flags);


#endif /* __ODY_SVC_H__ */
