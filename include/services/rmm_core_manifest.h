/*
 * Copyright (c) 2022-2023, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef RMM_CORE_MANIFEST_H
#define RMM_CORE_MANIFEST_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include <lib/cassert.h>

#define RMMD_MANIFEST_VERSION_MAJOR		U(0)
#define RMMD_MANIFEST_VERSION_MINOR		U(4)

#define RMM_CONSOLE_MAX_NAME_LEN		U(8)
#define RMM_MAX_ROOT_BUSES			U(4)

/*
 * Manifest version encoding:
 *	- Bit[31] RES0
 *	- Bits [30:16] Major version
 *	- Bits [15:0] Minor version
 */
#define SET_RMMD_MANIFEST_VERSION(_major, _minor)		\
	((((_major) & 0x7FFF) << 16) | ((_minor) & 0xFFFF))

#define RMMD_MANIFEST_VERSION	SET_RMMD_MANIFEST_VERSION(	\
				RMMD_MANIFEST_VERSION_MAJOR,	\
				RMMD_MANIFEST_VERSION_MINOR)

#define RMMD_GET_MANIFEST_VERSION_MAJOR(_version)		\
	((_version >> 16) & 0x7FFF)

#define RMMD_GET_MANIFEST_VERSION_MINOR(_version)		\
	(_version & 0xFFFF)

enum range_type {
	RMM_IO_RANGE_IO_COHERENT	= 0,
	RMM_IO_RANGE_FULLY_COHERENT	= 1,
	RMM_IO_RANGE_MAX		= 2
};

/* NS DRAM bank structure */
struct ns_dram_bank {
	uintptr_t base;			/* Base address */
	uint64_t size;			/* Size of bank */
};

CASSERT(offsetof(struct ns_dram_bank, base) == 0UL,
			rmm_manifest_base_unaligned);
CASSERT(offsetof(struct ns_dram_bank, size) == 8UL,
			rmm_manifest_size_unaligned);

/* NS DRAM layout info structure */
struct ns_dram_info {
	uint64_t num_banks;		/* Number of NS DRAM banks */
	struct ns_dram_bank *banks;	/* Pointer to ns_dram_bank[] */
	uint64_t checksum;		/* Checksum of ns_dram_info data */
};

CASSERT(offsetof(struct ns_dram_info, num_banks) == 0UL,
			rmm_manifest_num_banks_unaligned);
CASSERT(offsetof(struct ns_dram_info, banks) == 8UL,
			rmm_manifest_dram_data_unaligned);
CASSERT(offsetof(struct ns_dram_info, checksum) == 16UL,
			rmm_manifest_checksum_unaligned);

/* Console info structure */
struct console_info {
	uintptr_t base;			/* Console base address */
	uint64_t map_pages;		/* Num of pages to be mapped in RMM for the console MMIO */
	char name[RMM_CONSOLE_MAX_NAME_LEN];	/* Name of console */
	uint64_t clk_in_hz;		/* UART clock (in HZ) for the console */
	uint64_t baud_rate;		/* Baud rate */
	uint64_t flags;			/* Additional flags RES0 */
};

CASSERT(offsetof(struct console_info, base) == 0UL,
			rmm_manifest_console_base_unaligned);
CASSERT(offsetof(struct console_info, map_pages) == 8UL,
			rmm_manifest_console_map_pages_unaligned);
CASSERT(offsetof(struct console_info, name) == 16UL,
			rmm_manifest_console_name_unaligned);
CASSERT(offsetof(struct console_info, clk_in_hz) == 24UL,
			rmm_manifest_console_clk_in_hz_unaligned);
CASSERT(offsetof(struct console_info, baud_rate) == 32UL,
			rmm_manifest_console_baud_rate_unaligned);
CASSERT(offsetof(struct console_info, flags) == 40UL,
			rmm_manifest_console_flags_unaligned);

struct console_list {
	uint64_t num_consoles;		/* Number of consoles */
	struct console_info *consoles;	/* Pointer to ns_dram_bank[] */
	uint64_t checksum;		/* Checksum of ns_dram_info data */
};

CASSERT(offsetof(struct console_list, num_consoles) == 0UL,
			rmm_manifest_num_consoles);
CASSERT(offsetof(struct console_list, consoles) == 8UL,
			rmm_manifest_consoles);
CASSERT(offsetof(struct console_list, checksum) == 16UL,
			rmm_manifest_console_list_checksum);

/* PCIe segment structure */
struct pci_root_bus_info {
	uintptr_t ecam_base;	/* ECAM base address. Size is implicitly 256MB */
	uintptr_t smmu;		/* A pointer to an SMMU info structure */
	uint16_t segment;	/* PCIe segment identifier */
	uint8_t bus;		/* PCIe bus containing type-1 header */
};

CASSERT(offsetof(struct pci_root_bus_info, ecam_base) == 0UL,
			rmm_manifest_pci_root_bus_ecam_base_unaligned);
CASSERT(offsetof(struct pci_root_bus_info, smmu) == 8UL,
			rmm_manifest_pci_root_bus_segment_unaligned);
CASSERT(offsetof(struct pci_root_bus_info, segment) == 16UL,
			rmm_manifest_pci_root_bus_segment_unaligned);
CASSERT(offsetof(struct pci_root_bus_info, bus) == 18UL,
			rmm_manifest_pci_root_bus_bus_unaligned);

struct pci_root_bus_list {
	uint64_t num_pci_root_buses;		/* Number of pci_root_buses */
	struct pci_root_bus_info *pci_root_buses;	/* Pointer to pci_root_bus_info[] */
	uint64_t checksum;			/* Checksum of pci_root_bus_info data */
};

CASSERT(offsetof(struct pci_root_bus_list, num_pci_root_buses) == 0UL,
			rmm_manifest_num_pci_root_buses);
CASSERT(offsetof(struct pci_root_bus_list, pci_root_buses) == 8UL,
			rmm_manifest_pci_root_buses);
CASSERT(offsetof(struct pci_root_bus_list, checksum) == 16UL,
			rmm_manifest_pci_root_bus_list_checksum);

/* IO range structure */
struct io_range_info {
	uintptr_t base;		/* Start of the IO area */
	size_t size;		/* Size of the IO area */
};

CASSERT(offsetof(struct io_range_info, base) == 0UL,
			rmm_manifest_io_range_base_unaligned);
CASSERT(offsetof(struct io_range_info, size) == 8UL,
			rmm_manifest_io_range_size_unaligned);

struct io_range_list {
	uint64_t num_ranges;			/* Number of ranges */
	struct io_range_info *ranges;		/* Pointer to io_range_info[] */
	uint64_t checksum;			/* Checksum of io_range_info data */
};

CASSERT(offsetof(struct io_range_list, num_ranges) == 0UL,
			rmm_manifest_num_ranges);
CASSERT(offsetof(struct io_range_list, ranges) == 8UL,
			rmm_manifest_ranges);
CASSERT(offsetof(struct io_range_list, checksum) == 16UL,
			rmm_manifest_io_range_list_checksum);

/* Boot manifest core structure as per v0.4 */
struct rmm_manifest {
	uint32_t version;			/* Manifest version */
	uint32_t padding;			/* RES0 */
	uintptr_t plat_data;			/* Manifest platform data */
	struct ns_dram_info plat_dram;		/* Platform NS DRAM data (v0.2) */
	struct console_list plat_console;	/* Platform console list (v0.3) */
	struct pci_root_bus_list plat_pci_root_bus;			/* Platform ECAM list (v0.4) */
	struct io_range_list plat_io_range_list[RMM_IO_RANGE_MAX];	/* Platform IO range lists (v0.4) */
};

CASSERT(offsetof(struct rmm_manifest, version) == 0UL,
			rmm_manifest_version_unaligned);
CASSERT(offsetof(struct rmm_manifest, plat_data) == 8UL,
			rmm_manifest_plat_data_unaligned);
CASSERT(offsetof(struct rmm_manifest, plat_dram) == 16UL,
			rmm_manifest_plat_dram_unaligned);
CASSERT(offsetof(struct rmm_manifest, plat_console) == 40UL,
			rmm_manifest_plat_console_unaligned);
CASSERT(offsetof(struct rmm_manifest, plat_pci_root_bus) == 64UL,
			rmm_manifest_plat_pci_root_bus_unaligned);
CASSERT(offsetof(struct rmm_manifest, plat_io_range_list) == 88UL,
			rmm_manifest_plat_io_range_list_unaligned);

#endif /* RMM_CORE_MANIFEST_H */
