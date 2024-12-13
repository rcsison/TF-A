/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __PLAT_ODY_CONFIG_H__
#define __PLAT_ODY_CONFIG_H__

/* Used to initialize individual device IOBN security settings */
struct ody_stream_security_setting {
	uint32_t streamid;    /* id of instance 0, see ODY_PCC_DEV_CON_E_xxx */
	int      instances;   /* # of stream instances */
	/* following are applied to BOTH BUSX_STREAMS & DEVX/RSLX_STREAMS */
	int      strm_nsec;
	int      phys_nsec;
};

int plat_ody_get_iobn_count(void);
int plat_ody_get_cpt_count(void);
int plat_ody_get_mcc_count(void);
int plat_ody_get_pem_count(void);
unsigned int is_pem_in_ep_mode(int pem);
unsigned int is_pem_in_rc_mode(int pem);
unsigned int plat_configure_rid(void);
unsigned int plat_configure_cpt_rid(void);
struct ody_stream_security_setting *plat_get_ody_stream_security(int *count);
void plat_ody_set_secondary_cpu_jump_addr(int core_id, uint64_t entrypoint_addr);

#define ODY_GIC_ANB_REG_START 0x10012000
#define ODY_GIC_ANB_REG(offset) \
	ODY_GIC_BAR_E_GIC_PF_BAR0 + \
	ODY_GIC_ANB_REG_START + \
	offset
#define ODY_GIC_ANB_REG_SIZE 0x60

#define ODY_DSUUB_BAR0_REGION0_SIZE	4096
#define ODY_DSUUB_BAR0_REGION0_BASE	0

#define ODY_DSUUB_BAR0_REGION1_SIZE	4096
#define ODY_DSUUB_BAR0_REGION1_BASE	0x30000

#define ODY_DSUUB_BAR0_REGION2_SIZE	4096
#define ODY_DSUUB_BAR0_REGION2_BASE	0x80000

#define ODY_DSUUB_BAR0_REGION3_SIZE	4096
#define ODY_DSUUB_BAR0_REGION3_BASE	0x90000

#define ODY_DSUUB_BAR0_REGION4_SIZE	4096
#define ODY_DSUUB_BAR0_REGION4_BASE	0xB0000

/*
 * Number of channels supported per SOC.
 */
#define MAX_CHANNELS		20

#endif /* __PLAT_ODY_CONFIG_H__ */
