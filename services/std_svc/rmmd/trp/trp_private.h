/*
 * Copyright (c) 2021-2022, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef TRP_PRIVATE_H
#define TRP_PRIVATE_H

#include <services/rmmd_svc.h>
#include <trp_helpers.h>

/* Definitions for RMM-EL3 Interface ABI VERSION */
#define TRP_RMM_EL3_ABI_VERS_MAJOR	RMM_EL3_IFC_VERSION_MAJOR
#define TRP_RMM_EL3_ABI_VERS_MINOR	RMM_EL3_IFC_VERSION_MINOR
#define TRP_RMM_EL3_ABI_VERS	(((TRP_RMM_EL3_ABI_VERS_MAJOR & 0x7FFF) << 16) | \
				 (TRP_RMM_EL3_ABI_VERS_MINOR & 0xFFFF))

#define TRP_PLATFORM_CORE_COUNT		PLATFORM_CORE_COUNT

#ifndef __ASSEMBLER__

#include <stdint.h>

#define write_trp_arg(args, offset, val) (((args)->regs[offset >> 3])	\
					 = val)
/* RMI SMC64 FIDs handled by the TRP */
#define RMI_RMM_REQ_VERSION		SMC64_RMI_FID(U(0))
#define RMI_RMM_GRANULE_DELEGATE	SMC64_RMI_FID(U(1))
#define RMI_RMM_GRANULE_UNDELEGATE	SMC64_RMI_FID(U(2))
#define RMI_RMM_PDEV_CREATE		SMC64_RMI_FID(U(0x26))
#define RMI_RMM_PDEV_DESTROY		SMC64_RMI_FID(U(0x27))
#define RMI_RMM_PDEV_GET_STATE		SMC64_RMI_FID(U(0x28))

/* Definitions for RMI VERSION */
#define RMI_ABI_VERSION_MAJOR		U(0x0)
#define RMI_ABI_VERSION_MINOR		U(0x0)
#define RMI_ABI_VERSION			(((RMI_ABI_VERSION_MAJOR & 0x7FFF) \
								  << 16) | \
					 (RMI_ABI_VERSION_MINOR & 0xFFFF))

#define TRP_RMM_EL3_VERSION_GET_MAJOR(x)		\
				RMM_EL3_IFC_VERSION_GET_MAJOR((x))
#define TRP_RMM_EL3_VERSION_GET_MINOR(x)		\
				RMM_EL3_IFC_VERSION_GET_MAJOR_MINOR((x))

#define SET_MEMBER_RMI         SET_MEMBER

/*
 * RmiPdevParams
 * This structure contains parameters provided by Host during PDEV creation.
 * Width: 4096 (0x1000) bytes.
 */
#define PDEV_PARAM_AUX_GRANULES_MAX            U(32)
#define PDEV_PARAM_IOCOH_ADDR_RANGE_MAX                U(16)
#define PDEV_PARAM_FCOH_ADDR_RANGE_MAX         U(4)
/*
 * RmiAddressRange
 * This structure contains base and top value of an address range.
 * Width: 16 (0x10) bytes.
 */
struct rmi_address_range {
       /* Address: Base of the address range (inclusive) */
       SET_MEMBER_RMI(unsigned long base, 0, 0x8);
       /* Address: Top of the address range (exclusive) */
       SET_MEMBER_RMI(unsigned long top, 0x8, 0x10);
};

struct rmi_pdev_params {
       /* RmiPdevFlags: Flags */
       SET_MEMBER_RMI(unsigned long flags, 0, 0x8);
       /* Bits64: Physical device identifier */
       SET_MEMBER_RMI(unsigned long pdev_id, 0x8, 0x10);
       /* Bits16: Segment ID */
       SET_MEMBER_RMI(unsigned short segment_id, 0x10, 0x18);
       /* Bits16: ECAM base address */
       SET_MEMBER_RMI(unsigned short ecam_addr, 0x18, 0x20);
       /* UInt64: Root ID identifier */
       SET_MEMBER_RMI(unsigned long root_id, 0x20, 0x28);
       /* UInt64: Certificate identifier */
       SET_MEMBER_RMI(unsigned long cert_id, 0x28, 0x30);
       /* UInt64: Base requester ID range (inclusive) */
       SET_MEMBER_RMI(unsigned long rid_base, 0x30, 0x38);
       /* UInt64: Top of requester ID range (exclusive) */
       SET_MEMBER_RMI(unsigned long rid_top, 0x38, 0x40);
       /* RmiHashAlgorithm: Algorithm used to generate device digests */
       SET_MEMBER_RMI(unsigned char hash_algo, 0x40, 0x48);
       /* UInt64: Number of auxiliary granules */
       SET_MEMBER_RMI(unsigned long num_aux, 0x48, 0x50);
       /* UInt64: IDE stream identifier */
       SET_MEMBER_RMI(unsigned long ide_sid, 0x50, 0x58);
       /* UInt64: Number of non-coherent address ranges */
       SET_MEMBER_RMI(unsigned long ncoh_num_addr_range, 0x58, 0x60);
       /* UInt64: Number of coherent address ranges */
       SET_MEMBER_RMI(unsigned long coh_num_addr_range, 0x60, 0x100);
       /* Address: Addresses of auxiliary granules */
       SET_MEMBER_RMI(unsigned long aux[PDEV_PARAM_AUX_GRANULES_MAX], 0x100, 0x200);
       /* RmiAddressRange: IO-coherent address range */
       SET_MEMBER_RMI(struct rmi_address_range
                       iocoh_addr_range[PDEV_PARAM_IOCOH_ADDR_RANGE_MAX],
                       0x200, 0x300);
       /* RmiAddressRange: Fully coherent address range */
       SET_MEMBER_RMI(struct rmi_address_range
                       fcoh_addr_range[PDEV_PARAM_FCOH_ADDR_RANGE_MAX],
                       0x300, 0x1000);
};

/* Helper to issue SMC calls to BL31 */
uint64_t trp_smc(trp_args_t *);

/* The main function to executed only by Primary CPU */
void trp_main(void);

/* Setup TRP. Executed only by Primary CPU */
void trp_setup(uint64_t x0,
	       uint64_t x1,
	       uint64_t x2,
	       uint64_t x3);

/* Validate arguments for warm boot only */
int trp_validate_warmboot_args(uint64_t x0, uint64_t x1,
			       uint64_t x2, uint64_t x3);

#endif /* __ASSEMBLER__ */
#endif /* TRP_PRIVATE_H */
