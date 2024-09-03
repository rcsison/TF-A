/*
 * Copyright (c) 2024, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */
#ifndef MSF_H
#define MSF_H

#include <stdint.h>

#define MSF_RGN_MPL_ANY_MST_MASK        (1 << 0xCu)
#define MSF_RGN_MPL_SPX_MASK            (1 << 0xBu)
#define MSF_RGN_MPL_SPW_MASK            (1 << 0xAu)
#define MSF_RGN_MPL_SPR_MASK            (1 << 0x9u)
#define MSF_RGN_MPL_SUX_MASK            (1 << 0x8u)
#define MSF_RGN_MPL_SUW_MASK            (1 << 0x7u)
#define MSF_RGN_MPL_SUR_MASK            (1 << 0x6u)
#define MSF_RGN_MPL_NSPX_MASK           (1 << 0x5u)
#define MSF_RGN_MPL_NSPW_MASK           (1 << 0x4u)
#define MSF_RGN_MPL_NSPR_MASK           (1 << 0x3u)
#define MSF_RGN_MPL_NSUX_MASK           (1 << 0x2u)
#define MSF_RGN_MPL_NSUW_MASK           (1 << 0x1u)
#define MSF_RGN_MPL_NSUR_MASK           (1 << 0x0u)

#define MSF_RGN_MPL_SECURE_READ_MASK       (MSF_RGN_MPL_SUR_MASK | MSF_RGN_MPL_SPR_MASK)
#define MSF_RGN_MPL_SECURE_WRITE_MASK      (MSF_RGN_MPL_SUW_MASK | MSF_RGN_MPL_SPW_MASK)
#define MSF_RGN_MPL_SECURE_EXECUTE_MASK    (MSF_RGN_MPL_SUX_MASK | MSF_RGN_MPL_SPX_MASK)

#define MSF_RGN_MPL_NONSECURE_READ_MASK    (MSF_RGN_MPL_NSUR_MASK | MSF_RGN_MPL_NSPR_MASK)
#define MSF_RGN_MPL_NONSECURE_WRITE_MASK   (MSF_RGN_MPL_NSUW_MASK | MSF_RGN_MPL_NSPW_MASK)
#define MSF_RGN_MPL_NONSECURE_EXECUTE_MASK (MSF_RGN_MPL_NSUX_MASK | MSF_RGN_MPL_NSPX_MASK)


/* To be added in SCP framework in the MCN module */
#define MCN_CRP_BASE_OFFSET         UL(0x024000)
#define MCN_UARCH_S_OFFSET          UL(0x0E4000)
#define MCN_UARCH_S_CSR_OFFSET      UL(0x0004)
#define MCN_UARCH_S_CSR_MSF_BIT     12
#define MCN_ARCH_STATE_CUR_OFFSET   UL(0x0008)
#define MCN_ARCH_STATE_REQ_OFFSET   UL(0x0000)

#define MSF_CTRLR_START_OFFSET      UL(0xF4000)
#define MSF_COMP1_START_OFFSET      UL(0x104000)
#define MSF_COMP2_START_OFFSET      UL(0x114000)

enum comp_type {
    MSF_CTRLR_TYPE,
    MSF_COMP1_TYPE,
    MSF_COMP2_TYPE,
};

enum rgn_size {
  RGN_SIZE_0B    = (0x00u),
  RGN_SIZE_32B   = (0x05u),
  RGN_SIZE_64B,
  RGN_SIZE_128B,
  RGN_SIZE_256B,
  RGN_SIZE_512B,
  RGN_SIZE_1KB,
  RGN_SIZE_2KB,
  RGN_SIZE_4KB,
  RGN_SIZE_8KB,
  RGN_SIZE_16KB,
  RGN_SIZE_32KB,
  RGN_SIZE_64KB,
  RGN_SIZE_128KB,
  RGN_SIZE_256KB,
  RGN_SIZE_512KB,
  RGN_SIZE_1MB,
  RGN_SIZE_2MB,
  RGN_SIZE_4MB,
  RGN_SIZE_8MB,
  RGN_SIZE_16MB,
  RGN_SIZE_32MB,
  RGN_SIZE_64MB,
  RGN_SIZE_128MB,
  RGN_SIZE_256MB,
  RGN_SIZE_512MB,
  RGN_SIZE_1GB,
  RGN_SIZE_2GB,
  RGN_SIZE_16EB  = (0x40u),
};

struct master_perm {
    uint8_t mid;
    uint32_t mpl;
    bool mpe_en;
};

struct msf_rgns_config {
    uint8_t mcn_id;
    uintptr_t comp_base_addr;
    enum comp_type comp;
    uint8_t rgn_id;
    uint64_t base_addr;
    enum rgn_size size;
    struct master_perm *mpe;
    uint8_t num_mpe;
};

void msf_prog_mid(uintptr_t comp_base_addr,
                uint32_t mpe, uint32_t mid);

void msf_prog_mpl(uintptr_t comp_base_addr,
                uint32_t mpe, uint32_t mpl);

void
msf_prog_rgn_size(uintptr_t comp_base_addr, enum rgn_size size);

void
msf_prog_rgn_base(uintptr_t comp_base_addr, uint64_t base_addr);

void msf_set_mpe_enable(uintptr_t comp_base_addr,
                uint32_t mpe, bool enable);

void msf_set_rgn_enable(uintptr_t comp_base_addr,
                    bool enable);

void msf_set_global_lock(uintptr_t comp_base_addr,
                    bool enable);

void msf_set_pe_enable(uintptr_t comp_base_addr,
                bool enable);

void msf_select_rgn(uintptr_t comp_base_addr,
                uint32_t rgn_id);

void msf_bps_mask_en(uintptr_t comp_base_addr,
                    bool enable);

void msf_nc_snp_fw_dis(uintptr_t comp_base_addr,
                    bool enable);

uint8_t msf_get_prot_size(uintptr_t comp_base_addr);

void mcn_config_arch_state(uint32_t arch_state, uintptr_t mcn_base_addr);

void mcn_bypass_msf_ctrlr(uintptr_t mcn_base_addr, bool enable);

#endif /* MSF_H */
