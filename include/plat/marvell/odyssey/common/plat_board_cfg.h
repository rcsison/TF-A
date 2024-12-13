/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#ifndef __PLAT_BOARD_CFG_H__
#define __PLAT_BOARD_CFG_H__

#include "ody_def.h"

#define GHES_PTR_STAT_ADDR	0
#define GHES_PTR_STATUS		1
#define GHES_PTR_RING		2
#define GHES_PTRS		3

typedef struct boot_device_conf {
	int node;
	int boot_type;
	int controller;
	int cs;
} boot_device_conf_t;

typedef struct board_cfg {
	char board_model[64];
	int bmc_boot_twsi_bus;
	int bmc_boot_twsi_addr;
	int bmc_ipmi_twsi_bus;
	int bmc_ipmi_twsi_addr;
	int gpio_shutdown_ctl_in;
	int gpio_shutdown_ctl_out;
	uint32_t dmc_mask;
#if TRUSTED_BOARD_BOOT
	uint64_t trust_rot_addr;
	uint64_t trust_key_addr;
#endif
	boot_device_conf_t boot_dev;
	uint8_t dss_to_dimm_slot[DSS_COUNT];
} board_cfg_t;

/*
 * Default BERT ring size is small because errors stored here will
 * reset system (i.e. not many can occur).
 */
#define BERT_RAS_RING_SIZE	4

struct fdt_ghes {
	uint32_t id;
	uint32_t size[GHES_PTRS];
	void *base[GHES_PTRS];
	char name[8];
};

	#define MAX_GHES_OBJ	83
	typedef struct ras_config {
		struct fdt_ghes fdt_ghes[MAX_GHES_OBJ];
		int nr_ghes;
	} ras_config_t;

/* ASC region assignments in firmware */
typedef enum ccs_region_id {
	SEC_REGION_0,
	SECURE_NONPRESERVE = SEC_REGION_0,
	NSEC_REGION_0,
	NSECURE_NONPRESERVE = NSEC_REGION_0,
	NSEC_LMT_REGION,
	NSEC_PRESERVE_REGION_0,
	USER_PRESERVE_REGION_0,
	SEC_PRESERVE_REGION_0,
	CCS_REGION_IDX_MAX,
} ccs_region_index_t;

struct xspi_cs_config {
	bool config_valid;
	bool safemode_triggered;
	uint32_t read_seq_0;
	uint32_t read_seq_1;
	uint32_t read_seq_2;
	uint32_t prog_seq_0;
	uint32_t prog_seq_1;
	uint32_t prog_seq_2;
	uint32_t erase_seq_0;
	uint32_t erase_seq_1;
	uint32_t erase_seq_2;
};

typedef struct spi_config {
	uint32_t has_efivar;
	uint32_t efivar_offset;
	uint32_t is_secure;
	uint32_t cs[MAX_SPI_CS];
	uint32_t configured[MAX_SPI_CS];
	struct xspi_cs_config cs_configuration[MAX_SPI_BUS][MAX_SPI_CS];
} spi_config_t;

typedef struct plat_ody_board_cfg {
	board_cfg_t bcfg;
	spi_config_t spi_cfg[MAX_SPI_BUS];
	int reserved_os_memory_size;
	ras_config_t ras_config;
} plat_ody_board_cfg_t;

extern plat_ody_board_cfg_t * const plat_ody_bcfg;

#define SPI_CTRL0_ADDR	U(0x8040)
#define SPI_CTRL1_ADDR	U(0x8050)

#endif /* __PLAT_BOARD_CFG_H__ */
