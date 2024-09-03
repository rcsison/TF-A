/*
 * Copyright (c) 2024, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <stddef.h>

#include <common/debug.h>
#include <lib/mmio.h>
#include <lib/utils_def.h>
#include <drivers/arm/msf.h>
#include <drivers/arm/msf_private.h>

enum mcn_arch_state_t {
    ARCH_STATE_CFG,
    ARCH_STATE_RUN
};

/* Static helper functions */
static inline uint32_t msf_comp_read(uintptr_t comp_base_addr,
                            uint32_t offset)
{
   return mmio_read_32(comp_base_addr + offset);
}

static inline void msf_comp_write(uintptr_t comp_base_addr,
            uint32_t offset, uint32_t value)
{
    mmio_write_32(comp_base_addr + offset, value);
}

static void msf_comp_set_bit(uintptr_t comp_base_addr,
                uint32_t offset, uint32_t bit, bool enable)
{
    uint32_t val =  msf_comp_read(comp_base_addr, offset);
    if (enable)
        val |= (1 << bit);
    else
        val &= ~(1 << bit);
    msf_comp_write(comp_base_addr, offset, val);
}

static bool msf_comp_get_bit(uintptr_t comp_base_addr,
                uint32_t offset, uint32_t bit)
{
    return msf_comp_read(comp_base_addr, offset) & (1 << bit);
}

static void
msf_set_bit_check_stats(uintptr_t comp_base_addr,
        uint32_t config_reg, uint32_t status_reg,
        uint32_t bit, bool enable)
{
    msf_comp_set_bit(comp_base_addr, config_reg, bit, enable);
    while (msf_comp_get_bit(comp_base_addr, status_reg, bit) != enable);
}

/* Driver functions */
/*
 * When bypass mask is enabled the h/w bypass interface is ignored
 * and the bypass will be disabled from software
 */
void msf_bps_mask_en(uintptr_t comp_base_addr,
                    bool enable)
{
    msf_set_bit_check_stats(comp_base_addr, MSF_PE_CTRL_OFFSET,
                MSF_PE_ST_OFFSET, MSF_PE_CTRL_EN_BYPASS_BIT,
                enable);

}
void msf_select_rgn(uintptr_t comp_base_addr,
                uint32_t rgn_id)
{
    msf_comp_write(comp_base_addr, MSF_RWE_CTRL_OFFSET, rgn_id);
}

void msf_set_pe_enable(uintptr_t comp_base_addr,
                bool enable)
{
    msf_set_bit_check_stats(comp_base_addr, MSF_PE_CTRL_OFFSET,
                MSF_PE_ST_OFFSET, MSF_PE_CTRL_EN_BIT,
                enable);
}

uint8_t msf_get_prot_size(uintptr_t comp_base_addr)
{
    return ((msf_comp_read(comp_base_addr, MSF_FC_CFG2_OFFSET) &
                    MSF_FC_CFG2_PROT_SIZE_MASK) >> MSF_FC_CFG2_PROT_SIZE_POS);
}

void msf_set_global_lock(uintptr_t comp_base_addr,
                    bool enable)
{
    const uint32_t val = enable ? MSF_LD_CTRL_LOCK_LOCKED : MSF_LD_CTRL_LOCK_UNLOCKED;
    msf_comp_write(comp_base_addr, MSF_LD_CTRL_OFSET, val);
}

void msf_set_rgn_enable(uintptr_t comp_base_addr,
                    bool enable)
{
    msf_comp_set_bit(comp_base_addr, MSF_RGN_CTRL0_OFFSET, MSF_RGN_CTRL0_EN_BIT, enable);
}
void msf_set_mpe_enable(uintptr_t comp_base_addr,
                uint32_t mpe, bool enable)
{
   msf_set_bit_check_stats(comp_base_addr, MSF_RGN_CTRL1_OFFSET,
                MSF_RGN_ST_OFFSET, MSF_RGN_CTRL1_MPE_EN_BIT(mpe),
                enable);
}

void
msf_prog_rgn_base(uintptr_t comp_base_addr, uint64_t base_addr)
{
    msf_comp_write(comp_base_addr, MSF_RGN_CFG0_OFFSET, base_addr);
    msf_comp_write(comp_base_addr, MSF_RGN_CFG1_OFFSET, (base_addr >> 32));
}

void
msf_prog_rgn_size(uintptr_t comp_base_addr, enum rgn_size size)
{
    /* Currently only support base_addr + size */
    assert(!msf_comp_get_bit(comp_base_addr, MSF_RGN_SIZE_OFFSET, MSF_RGN_SIZE_MULNPO2_BIT));

    assert(size >=0x5 && size <= 0x40);
    msf_comp_write(comp_base_addr, MSF_RGN_SIZE_OFFSET, size & MSF_RGN_SIZE_SIZE_MASK);
}

void msf_prog_mpl(uintptr_t comp_base_addr,
                uint32_t mpe, uint32_t mpl)
{
    msf_comp_write(comp_base_addr, MSF_RGN_MPL_OFFSET(mpe), mpl & MSF_RGN_MPL_EN_MASK);
}

void msf_prog_mid(uintptr_t comp_base_addr,
                uint32_t mpe, uint32_t mid)
{
    msf_comp_write(comp_base_addr, MSF_RGN_MID_OFFSET(mpe), mid);
}
void msf_nc_snp_fw_dis(uintptr_t comp_base_addr,
                    bool enable)
{
    msf_set_bit_check_stats(comp_base_addr, MSF_PE_CTRL_OFFSET,
                MSF_PE_ST_OFFSET, MSF_PE_CTRL_NC_SNP_FW_DIS_BIT,
                enable);
}

/* TODO: To remove this later
         To be implemented in SCP framework */
void mcn_config_arch_state(uint32_t arch_state, uintptr_t mcn_base_addr)
{
    uint32_t val;

    assert((arch_state == ARCH_STATE_CFG) || (arch_state == ARCH_STATE_RUN));

    val = mmio_read_32(mcn_base_addr + MCN_CRP_BASE_OFFSET + MCN_ARCH_STATE_CUR_OFFSET);
    if(arch_state == val) {
        return;
    }

    mmio_write_32((mcn_base_addr + MCN_CRP_BASE_OFFSET + MCN_ARCH_STATE_REQ_OFFSET), arch_state);
    while (mmio_read_32(mcn_base_addr + MCN_CRP_BASE_OFFSET + MCN_ARCH_STATE_CUR_OFFSET)!= arch_state);
}

/* This is just a hack added by the MSF team for bypassing ctrlr */
void mcn_bypass_msf_ctrlr(uintptr_t mcn_base_addr, bool enable)
{
    uint32_t val;

    val = mmio_read_32(mcn_base_addr + MCN_UARCH_S_OFFSET + MCN_UARCH_S_CSR_OFFSET);
    if (enable) {
        val |= (1 << MCN_UARCH_S_CSR_MSF_BIT);
    } else {
        val &= ~(1 << MCN_UARCH_S_CSR_MSF_BIT);
    }
    mmio_write_32((mcn_base_addr + MCN_UARCH_S_OFFSET + MCN_UARCH_S_CSR_OFFSET), val);
}
