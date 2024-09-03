/*
 * Copyright (c) 2024, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <platform_def.h>
#include <common/debug.h>
#include <plat/arm/common/plat_arm.h>
#include <drivers/arm/msf.h>

#define MPE(n)   n

#define ARCH_STATE_CFG          0
#define ARCH_STATE_RUN          1

#define DEFAULT_CONFIG_AGENT    0x0U
#define CTRLR_MAX_RGN_ID        0x3
#define COMP_MAX_RGN_ID         0x8
#define DEFAULT_COMP_RGN        0x0
#define MAX_MPE_COUNT           0x4

static void msf_configure_mpe(uintptr_t comp_base_addr,
                uint8_t mpe, uint32_t mid, uint32_t mpl)
{
    /* Disable MPE if already enabled */
    msf_set_mpe_enable(comp_base_addr, mpe, false);

    /* Configure protections */
    msf_prog_mpl(comp_base_addr, mpe, mpl);

    /* Configure master ID */
    msf_prog_mid(comp_base_addr, mpe, mid);

    /* Enable MPE */
    msf_set_mpe_enable(comp_base_addr, mpe, true);
}

/**********************************************************
 *
 *          MSF Component configuration
 *
 ***********************************************************/
static void msf_configure_comp_rgn(const struct msf_rgns_config *comp_rgn)
{
    int i;

    /* Initially disable rgn */
    msf_select_rgn(comp_rgn->comp_base_addr, comp_rgn->rgn_id);
    msf_set_rgn_enable(comp_rgn->comp_base_addr, false);

    if ((comp_rgn->comp != MSF_CTRLR_TYPE) && (comp_rgn->rgn_id != DEFAULT_COMP_RGN)) {
        /* Configure rgn base address and size */
        msf_prog_rgn_base(comp_rgn->comp_base_addr, comp_rgn->base_addr);
        msf_prog_rgn_size(comp_rgn->comp_base_addr, comp_rgn->size);
    }

    for (i = 0; i < comp_rgn->num_mpe; i++) {
        if (true == comp_rgn->mpe[i].mpe_en) {
        /* Configure the Master Permission entry */
            msf_configure_mpe(comp_rgn->comp_base_addr, MPE(i), comp_rgn->mpe[i].mid, comp_rgn->mpe[i].mpl);
        }
        else {
            msf_set_mpe_enable(comp_rgn->comp_base_addr, MPE(i), false);
        }
    }
    /* Enable rgn */
    msf_set_rgn_enable(comp_rgn->comp_base_addr, true);
}

void msf_comp_rgn_init(struct msf_rgns_config *comp_rgn)
{
    uint8_t prot_size;

    assert(comp_rgn->comp_base_addr != 0U);

    /* All the fields of rgn 0 are non-configurable (RO) */
    if (comp_rgn->comp == MSF_CTRLR_TYPE) {
        assert(comp_rgn->rgn_id <= CTRLR_MAX_RGN_ID);
        if (0 == comp_rgn->rgn_id) {
            return;
        } else if (1 == comp_rgn->rgn_id && (comp_rgn->mpe[0].mid == DEFAULT_CONFIG_AGENT)) {
            return;
        }
    } else {
        assert(comp_rgn->rgn_id <= COMP_MAX_RGN_ID);
        /*
         * Read the PROT_SIZE register and make sure that the requested address
         * range is within the Protection size limits
         * Valid Address range = 0x0000_0000 + PROT_SIZE
         */
        prot_size = msf_get_prot_size(comp_rgn->comp_base_addr);
        assert((prot_size != 0) && (prot_size >= 0x5));
        assert((comp_rgn->size) <= prot_size);
    }
    msf_configure_comp_rgn(comp_rgn);
}

/**********************************************************
 *
 *          MSF Controller configuration
 *
 ***********************************************************/
void msf_component_init(uintptr_t comp_base_addr, enum comp_type comp)
{
    assert(comp_base_addr!= 0U);
    msf_bps_mask_en(comp_base_addr, true);
    if (comp == MSF_COMP2_TYPE)
    {
        msf_nc_snp_fw_dis(comp_base_addr, true);
    }
    msf_set_pe_enable(comp_base_addr, false);
}

void msf_component_complete(uintptr_t comp_base_addr, enum comp_type comp)
{
    assert(comp_base_addr!= 0U);
    msf_set_pe_enable(comp_base_addr, true);
}

#if BYPASS_COMP_EN
void msf_put_comp_bypass_mode(uintptr_t mcn_base_addr, uintptr_t comp_base_addr, enum comp_type comp)
{
    int i;
    assert(mcn_base_addr != 0U);
    assert(comp_base_addr != 0U);

    mcn_bypass_msf_ctrlr(mcn_base_addr, true);
    if (comp == MSF_COMP2_TYPE)
    {
        msf_nc_snp_fw_dis(comp_base_addr, true);
    }
    msf_bps_mask_en(comp_base_addr, true);
    msf_set_pe_enable(comp_base_addr, false);

    /* Initially disable region0 */
    msf_select_rgn(comp_base_addr, 0);
    msf_set_rgn_enable(comp_base_addr, false);

    /* Disable all the MPE's */
    for (i = 0; i < MAX_MPE_COUNT; i++) {
        msf_set_mpe_enable(comp_base_addr, MPE(i), false);
    }

    /* Configure to allow any master ID */
    msf_prog_mpl(comp_base_addr, MPE(0), 0x1fff);

    /* Enable MPE0 */
    msf_set_mpe_enable(comp_base_addr, MPE(0), true);

    /* Enable region0 */
    msf_set_rgn_enable(comp_base_addr, true);
    msf_set_pe_enable(comp_base_addr, true);

}
#endif
/**********************************************************
 *
 *          MCN ARCH state configuration
 *
 ***********************************************************/
void mcn_init(uintptr_t mcn_base_addr)
{
    mcn_config_arch_state(ARCH_STATE_CFG, mcn_base_addr);
}

void mcn_complete(uintptr_t mcn_base_addr)
{
    mcn_config_arch_state(ARCH_STATE_RUN, mcn_base_addr);
}
