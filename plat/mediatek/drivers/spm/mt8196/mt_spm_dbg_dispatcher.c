/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <lpm_v2/mt_lp_api.h>
#include <lpm_v2/mt_lp_rm.h>
#include <lpm_v2/mt_lp_rqm.h>
#include <lpm_v2/mt_lpm_dispatch.h>
#include <lpm_v2/mt_lpm_smc.h>

#include <common/debug.h>
#include <lib/mmio.h>
#include <platform_def.h>

#include "../common/mt_spm_constraint.h"
#include "../common/mt_spm_smc.h"
#include "../version/cond_check/inc/mt_spm_cond.h"
#include "constraints/mt_spm_rc_api.h"
#include "mt_plat_spm_setting.h"
#include "mt_spm.h"
#include "mt_spm_conservation.h"
#include "mt_spm_dispatcher.h"
#include "mt_spm_doe_resource_ctrl.h"
#include "mt_spm_hwreq.h"
#include "mt_spm_idle.h"
#include "mt_spm_internal.h"
#include "mt_spm_pmic_lp.h"
#include "mt_spm_suspend.h"

int contraint_update_status(unsigned int id, unsigned int act,
			    unsigned int type, void *value)
{
	struct rc_common_state notify;

	notify.id = id;
	notify.act = act;
	notify.type = type;
	notify.value = value;

	return mt_lp_rm_do_update(-1, PLAT_RC_STATUS, &notify);
}

int contraint_do_valid(unsigned int id, unsigned int act,
		       unsigned int valid,
		       struct constraint_status *d_con,
		       unsigned int *result)
{
	if (!d_con || !result)
		return -1;

	if (act & MT_LPM_SMC_ACT_GET) {
		struct rc_common_state st;

		st.id = id;
		st.act = act;
		st.type = CONSTRAINT_GET_VALID;
		st.value = (void *)d_con;
		mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
		*result = !!(d_con->is_valid & valid);
	} else {
		d_con->is_valid = (uint16_t)valid;
		contraint_update_status((unsigned int)id,
					(unsigned int)act,
					CONSTRAINT_UPDATE_VALID,
					(void *)d_con);
	}

	return 0;
}

void save_pwr_ctrl(struct pwr_ctrl *pwrctrl,
		   unsigned int index,
		   unsigned int val)
{
	if (!pwrctrl)
		return;

	struct resource_req_status generic_spm_resource_req = {
		.id = MT_LP_RQ_ID_ALL_USAGE,
		.val = 0,
	};

	switch (index) {
	case PW_PCM_FLAGS:
		pwrctrl->pcm_flags = val;
		break;
	case PW_PCM_FLAGS_CUST:
		pwrctrl->pcm_flags_cust = val;
		break;
	case PW_PCM_FLAGS_CUST_SET:
		pwrctrl->pcm_flags_cust_set = val;
		break;
	case PW_PCM_FLAGS_CUST_CLR:
		pwrctrl->pcm_flags_cust_clr = val;
		break;
	case PW_PCM_FLAGS1:
		pwrctrl->pcm_flags1 = val;
		break;
	case PW_PCM_FLAGS1_CUST:
		pwrctrl->pcm_flags1_cust = val;
		break;
	case PW_PCM_FLAGS1_CUST_SET:
		pwrctrl->pcm_flags1_cust_set = val;
		break;
	case PW_PCM_FLAGS1_CUST_CLR:
		pwrctrl->pcm_flags1_cust_clr = val;
		break;
	case PW_TIMER_VAL:
		pwrctrl->timer_val = val;
		break;
	case PW_TIMER_VAL_CUST:
		pwrctrl->timer_val_cust = val;
		break;
	case PW_TIMER_VAL_RAMP_EN:
		pwrctrl->timer_val_ramp_en = val;
		break;
	case PW_TIMER_VAL_RAMP_EN_SEC:
		pwrctrl->timer_val_ramp_en_sec = val;
		break;
	case PW_WAKE_SRC:
		pwrctrl->wake_src = val;
		break;
	case PW_WAKE_SRC_CUST:
		pwrctrl->wake_src_cust = val;
		break;
	case PW_WAKELOCK_TIMER_VAL:
		pwrctrl->wakelock_timer_val = val;
		break;
	case PW_WDT_DISABLE:
		pwrctrl->wdt_disable = val;
		break;

	/* SPM_SRC_REQ */
	case PW_REG_SPM_ADSP_MAILBOX_REQ:
		pwrctrl->reg_spm_adsp_mailbox_req = val;
		break;
	case PW_REG_SPM_APSRC_REQ:
		pwrctrl->reg_spm_apsrc_req = val;
		break;
	case PW_REG_SPM_DDREN_REQ:
		pwrctrl->reg_spm_ddren_req = val;
		break;
	case PW_REG_SPM_DVFS_REQ:
		pwrctrl->reg_spm_dvfs_req = val;
		break;
	case PW_REG_SPM_EMI_REQ:
		pwrctrl->reg_spm_emi_req = val;
		break;
	case PW_REG_SPM_F26M_REQ:
		pwrctrl->reg_spm_f26m_req = val;
		break;
	case PW_REG_SPM_INFRA_REQ:
		pwrctrl->reg_spm_infra_req = val;
		break;
	case PW_REG_SPM_PMIC_REQ:
		pwrctrl->reg_spm_pmic_req = val;
		break;
	case PW_REG_SPM_SCP_MAILBOX_REQ:
		pwrctrl->reg_spm_scp_mailbox_req = val;
		break;
	case PW_REG_SPM_SSPM_MAILBOX_REQ:
		pwrctrl->reg_spm_sspm_mailbox_req = val;
		break;
	case PW_REG_SPM_SW_MAILBOX_REQ:
		pwrctrl->reg_spm_sw_mailbox_req = val;
		break;
	case PW_REG_SPM_VCORE_REQ:
		pwrctrl->reg_spm_vcore_req = val;
		break;
	case PW_REG_SPM_VRF18_REQ:
		pwrctrl->reg_spm_vrf18_req = val;
		break;

	/* SPM_SRC_MASK_0 */
	case PW_REG_APIFR_APSRC_RMB:
		pwrctrl->reg_apifr_apsrc_rmb = val;
		break;
	case PW_REG_APIFR_DDREN_RMB:
		pwrctrl->reg_apifr_ddren_rmb = val;
		break;
	case PW_REG_APIFR_EMI_RMB:
		pwrctrl->reg_apifr_emi_rmb = val;
		break;
	case PW_REG_APIFR_INFRA_RMB:
		pwrctrl->reg_apifr_infra_rmb = val;
		break;
	case PW_REG_APIFR_PMIC_RMB:
		pwrctrl->reg_apifr_pmic_rmb = val;
		break;
	case PW_REG_APIFR_SRCCLKENA_MB:
		pwrctrl->reg_apifr_srcclkena_mb = val;
		break;
	case PW_REG_APIFR_VCORE_RMB:
		pwrctrl->reg_apifr_vcore_rmb = val;
		break;
	case PW_REG_APIFR_VRF18_RMB:
		pwrctrl->reg_apifr_vrf18_rmb = val;
		break;
	case PW_REG_APU_APSRC_RMB:
		pwrctrl->reg_apu_apsrc_rmb = val;
		break;
	case PW_REG_APU_DDREN_RMB:
		pwrctrl->reg_apu_ddren_rmb = val;
		break;
	case PW_REG_APU_EMI_RMB:
		pwrctrl->reg_apu_emi_rmb = val;
		break;
	case PW_REG_APU_INFRA_RMB:
		pwrctrl->reg_apu_infra_rmb = val;
		break;
	case PW_REG_APU_PMIC_RMB:
		pwrctrl->reg_apu_pmic_rmb = val;
		break;
	case PW_REG_APU_SRCCLKENA_MB:
		pwrctrl->reg_apu_srcclkena_mb = val;
		break;
	case PW_REG_APU_VCORE_RMB:
		pwrctrl->reg_apu_vcore_rmb = val;
		break;
	case PW_REG_APU_VRF18_RMB:
		pwrctrl->reg_apu_vrf18_rmb = val;
		break;
	case PW_REG_AUDIO_APSRC_RMB:
		pwrctrl->reg_audio_apsrc_rmb = val;
		break;
	case PW_REG_AUDIO_DDREN_RMB:
		pwrctrl->reg_audio_ddren_rmb = val;
		break;
	case PW_REG_AUDIO_EMI_RMB:
		pwrctrl->reg_audio_emi_rmb = val;
		break;
	case PW_REG_AUDIO_INFRA_RMB:
		pwrctrl->reg_audio_infra_rmb = val;
		break;
	case PW_REG_AUDIO_PMIC_RMB:
		pwrctrl->reg_audio_pmic_rmb = val;
		break;
	case PW_REG_AUDIO_SRCCLKENA_MB:
		pwrctrl->reg_audio_srcclkena_mb = val;
		break;
	case PW_REG_AUDIO_VCORE_RMB:
		pwrctrl->reg_audio_vcore_rmb = val;
		break;
	case PW_REG_AUDIO_VRF18_RMB:
		pwrctrl->reg_audio_vrf18_rmb = val;
		break;

	/* SPM_SRC_MASK_1 */
	case PW_REG_AUDIO_DSP_APSRC_RMB:
		pwrctrl->reg_audio_dsp_apsrc_rmb = val;
		break;
	case PW_REG_AUDIO_DSP_DDREN_RMB:
		pwrctrl->reg_audio_dsp_ddren_rmb = val;
		break;
	case PW_REG_AUDIO_DSP_EMI_RMB:
		pwrctrl->reg_audio_dsp_emi_rmb = val;
		break;
	case PW_REG_AUDIO_DSP_INFRA_RMB:
		pwrctrl->reg_audio_dsp_infra_rmb = val;
		break;
	case PW_REG_AUDIO_DSP_PMIC_RMB:
		pwrctrl->reg_audio_dsp_pmic_rmb = val;
		break;
	case PW_REG_AUDIO_DSP_SRCCLKENA_MB:
		pwrctrl->reg_audio_dsp_srcclkena_mb = val;
		break;
	case PW_REG_AUDIO_DSP_VCORE_RMB:
		pwrctrl->reg_audio_dsp_vcore_rmb = val;
		break;
	case PW_REG_AUDIO_DSP_VRF18_RMB:
		pwrctrl->reg_audio_dsp_vrf18_rmb = val;
		break;
	case PW_REG_CAM_APSRC_RMB:
		pwrctrl->reg_cam_apsrc_rmb = val;
		break;
	case PW_REG_CAM_DDREN_RMB:
		pwrctrl->reg_cam_ddren_rmb = val;
		break;
	case PW_REG_CAM_EMI_RMB:
		pwrctrl->reg_cam_emi_rmb = val;
		break;
	case PW_REG_CAM_INFRA_RMB:
		pwrctrl->reg_cam_infra_rmb = val;
		break;
	case PW_REG_CAM_PMIC_RMB:
		pwrctrl->reg_cam_pmic_rmb = val;
		break;
	case PW_REG_CAM_SRCCLKENA_MB:
		pwrctrl->reg_cam_srcclkena_mb = val;
		break;
	case PW_REG_CAM_VRF18_RMB:
		pwrctrl->reg_cam_vrf18_rmb = val;
		break;
	case PW_REG_CCIF_APSRC_RMB:
		pwrctrl->reg_ccif_apsrc_rmb = val;
		break;

	/* SPM_SRC_MASK_2 */
	case PW_REG_CCIF_EMI_RMB:
		pwrctrl->reg_ccif_emi_rmb = val;
		break;
	case PW_REG_CCIF_INFRA_RMB:
		pwrctrl->reg_ccif_infra_rmb = val;
		break;

	/* SPM_SRC_MASK_3 */
	case PW_REG_CCIF_PMIC_RMB:
		pwrctrl->reg_ccif_pmic_rmb = val;
		break;
	case PW_REG_CCIF_SRCCLKENA_MB:
		pwrctrl->reg_ccif_srcclkena_mb = val;
		break;

	/* SPM_SRC_MASK_4 */
	case PW_REG_CCIF_VCORE_RMB:
		pwrctrl->reg_ccif_vcore_rmb = val;
		break;
	case PW_REG_CCIF_VRF18_RMB:
		pwrctrl->reg_ccif_vrf18_rmb = val;
		break;
	case PW_REG_CCU_APSRC_RMB:
		pwrctrl->reg_ccu_apsrc_rmb = val;
		break;
	case PW_REG_CCU_DDREN_RMB:
		pwrctrl->reg_ccu_ddren_rmb = val;
		break;
	case PW_REG_CCU_EMI_RMB:
		pwrctrl->reg_ccu_emi_rmb = val;
		break;
	case PW_REG_CCU_INFRA_RMB:
		pwrctrl->reg_ccu_infra_rmb = val;
		break;
	case PW_REG_CCU_PMIC_RMB:
		pwrctrl->reg_ccu_pmic_rmb = val;
		break;
	case PW_REG_CCU_SRCCLKENA_MB:
		pwrctrl->reg_ccu_srcclkena_mb = val;
		break;
	case PW_REG_CCU_VRF18_RMB:
		pwrctrl->reg_ccu_vrf18_rmb = val;
		break;
	case PW_REG_CG_CHECK_APSRC_RMB:
		pwrctrl->reg_cg_check_apsrc_rmb = val;
		break;

	/* SPM_SRC_MASK_5 */
	case PW_REG_CG_CHECK_DDREN_RMB:
		pwrctrl->reg_cg_check_ddren_rmb = val;
		break;
	case PW_REG_CG_CHECK_EMI_RMB:
		pwrctrl->reg_cg_check_emi_rmb = val;
		break;
	case PW_REG_CG_CHECK_INFRA_RMB:
		pwrctrl->reg_cg_check_infra_rmb = val;
		break;
	case PW_REG_CG_CHECK_PMIC_RMB:
		pwrctrl->reg_cg_check_pmic_rmb = val;
		break;
	case PW_REG_CG_CHECK_SRCCLKENA_MB:
		pwrctrl->reg_cg_check_srcclkena_mb = val;
		break;
	case PW_REG_CG_CHECK_VCORE_RMB:
		pwrctrl->reg_cg_check_vcore_rmb = val;
		break;
	case PW_REG_CG_CHECK_VRF18_RMB:
		pwrctrl->reg_cg_check_vrf18_rmb = val;
		break;
	case PW_REG_CKSYS_APSRC_RMB:
		pwrctrl->reg_cksys_apsrc_rmb = val;
		break;
	case PW_REG_CKSYS_DDREN_RMB:
		pwrctrl->reg_cksys_ddren_rmb = val;
		break;
	case PW_REG_CKSYS_EMI_RMB:
		pwrctrl->reg_cksys_emi_rmb = val;
		break;
	case PW_REG_CKSYS_INFRA_RMB:
		pwrctrl->reg_cksys_infra_rmb = val;
		break;
	case PW_REG_CKSYS_PMIC_RMB:
		pwrctrl->reg_cksys_pmic_rmb = val;
		break;
	case PW_REG_CKSYS_SRCCLKENA_MB:
		pwrctrl->reg_cksys_srcclkena_mb = val;
		break;
	case PW_REG_CKSYS_VCORE_RMB:
		pwrctrl->reg_cksys_vcore_rmb = val;
		break;
	case PW_REG_CKSYS_VRF18_RMB:
		pwrctrl->reg_cksys_vrf18_rmb = val;
		break;
	case PW_REG_CKSYS_1_APSRC_RMB:
		pwrctrl->reg_cksys_1_apsrc_rmb = val;
		break;
	case PW_REG_CKSYS_1_DDREN_RMB:
		pwrctrl->reg_cksys_1_ddren_rmb = val;
		break;
	case PW_REG_CKSYS_1_EMI_RMB:
		pwrctrl->reg_cksys_1_emi_rmb = val;
		break;
	case PW_REG_CKSYS_1_INFRA_RMB:
		pwrctrl->reg_cksys_1_infra_rmb = val;
		break;
	case PW_REG_CKSYS_1_PMIC_RMB:
		pwrctrl->reg_cksys_1_pmic_rmb = val;
		break;
	case PW_REG_CKSYS_1_SRCCLKENA_MB:
		pwrctrl->reg_cksys_1_srcclkena_mb = val;
		break;
	case PW_REG_CKSYS_1_VCORE_RMB:
		pwrctrl->reg_cksys_1_vcore_rmb = val;
		break;
	case PW_REG_CKSYS_1_VRF18_RMB:
		pwrctrl->reg_cksys_1_vrf18_rmb = val;
		break;

	/* SPM_SRC_MASK_6 */
	case PW_REG_CKSYS_2_APSRC_RMB:
		pwrctrl->reg_cksys_2_apsrc_rmb = val;
		break;
	case PW_REG_CKSYS_2_DDREN_RMB:
		pwrctrl->reg_cksys_2_ddren_rmb = val;
		break;
	case PW_REG_CKSYS_2_EMI_RMB:
		pwrctrl->reg_cksys_2_emi_rmb = val;
		break;
	case PW_REG_CKSYS_2_INFRA_RMB:
		pwrctrl->reg_cksys_2_infra_rmb = val;
		break;
	case PW_REG_CKSYS_2_PMIC_RMB:
		pwrctrl->reg_cksys_2_pmic_rmb = val;
		break;
	case PW_REG_CKSYS_2_SRCCLKENA_MB:
		pwrctrl->reg_cksys_2_srcclkena_mb = val;
		break;
	case PW_REG_CKSYS_2_VCORE_RMB:
		pwrctrl->reg_cksys_2_vcore_rmb = val;
		break;
	case PW_REG_CKSYS_2_VRF18_RMB:
		pwrctrl->reg_cksys_2_vrf18_rmb = val;
		break;
	case PW_REG_CONN_APSRC_RMB:
		pwrctrl->reg_conn_apsrc_rmb = val;
		break;
	case PW_REG_CONN_DDREN_RMB:
		pwrctrl->reg_conn_ddren_rmb = val;
		break;
	case PW_REG_CONN_EMI_RMB:
		pwrctrl->reg_conn_emi_rmb = val;
		break;
	case PW_REG_CONN_INFRA_RMB:
		pwrctrl->reg_conn_infra_rmb = val;
		break;
	case PW_REG_CONN_PMIC_RMB:
		pwrctrl->reg_conn_pmic_rmb = val;
		break;
	case PW_REG_CONN_SRCCLKENA_MB:
		pwrctrl->reg_conn_srcclkena_mb = val;
		break;
	case PW_REG_CONN_SRCCLKENB_MB:
		pwrctrl->reg_conn_srcclkenb_mb = val;
		break;
	case PW_REG_CONN_VCORE_RMB:
		pwrctrl->reg_conn_vcore_rmb = val;
		break;
	case PW_REG_CONN_VRF18_RMB:
		pwrctrl->reg_conn_vrf18_rmb = val;
		break;
	case PW_REG_CORECFG_APSRC_RMB:
		pwrctrl->reg_corecfg_apsrc_rmb = val;
		break;
	case PW_REG_CORECFG_DDREN_RMB:
		pwrctrl->reg_corecfg_ddren_rmb = val;
		break;
	case PW_REG_CORECFG_EMI_RMB:
		pwrctrl->reg_corecfg_emi_rmb = val;
		break;
	case PW_REG_CORECFG_INFRA_RMB:
		pwrctrl->reg_corecfg_infra_rmb = val;
		break;
	case PW_REG_CORECFG_PMIC_RMB:
		pwrctrl->reg_corecfg_pmic_rmb = val;
		break;
	case PW_REG_CORECFG_SRCCLKENA_MB:
		pwrctrl->reg_corecfg_srcclkena_mb = val;
		break;
	case PW_REG_CORECFG_VCORE_RMB:
		pwrctrl->reg_corecfg_vcore_rmb = val;
		break;
	case PW_REG_CORECFG_VRF18_RMB:
		pwrctrl->reg_corecfg_vrf18_rmb = val;
		break;

	/* SPM_SRC_MASK_7 */
	case PW_REG_CPUEB_APSRC_RMB:
		pwrctrl->reg_cpueb_apsrc_rmb = val;
		break;
	case PW_REG_CPUEB_DDREN_RMB:
		pwrctrl->reg_cpueb_ddren_rmb = val;
		break;
	case PW_REG_CPUEB_EMI_RMB:
		pwrctrl->reg_cpueb_emi_rmb = val;
		break;
	case PW_REG_CPUEB_INFRA_RMB:
		pwrctrl->reg_cpueb_infra_rmb = val;
		break;
	case PW_REG_CPUEB_PMIC_RMB:
		pwrctrl->reg_cpueb_pmic_rmb = val;
		break;
	case PW_REG_CPUEB_SRCCLKENA_MB:
		pwrctrl->reg_cpueb_srcclkena_mb = val;
		break;
	case PW_REG_CPUEB_VCORE_RMB:
		pwrctrl->reg_cpueb_vcore_rmb = val;
		break;
	case PW_REG_CPUEB_VRF18_RMB:
		pwrctrl->reg_cpueb_vrf18_rmb = val;
		break;
	case PW_REG_DISP0_APSRC_RMB:
		pwrctrl->reg_disp0_apsrc_rmb = val;
		break;
	case PW_REG_DISP0_DDREN_RMB:
		pwrctrl->reg_disp0_ddren_rmb = val;
		break;
	case PW_REG_DISP0_EMI_RMB:
		pwrctrl->reg_disp0_emi_rmb = val;
		break;
	case PW_REG_DISP0_INFRA_RMB:
		pwrctrl->reg_disp0_infra_rmb = val;
		break;
	case PW_REG_DISP0_PMIC_RMB:
		pwrctrl->reg_disp0_pmic_rmb = val;
		break;
	case PW_REG_DISP0_SRCCLKENA_MB:
		pwrctrl->reg_disp0_srcclkena_mb = val;
		break;
	case PW_REG_DISP0_VRF18_RMB:
		pwrctrl->reg_disp0_vrf18_rmb = val;
		break;
	case PW_REG_DISP1_APSRC_RMB:
		pwrctrl->reg_disp1_apsrc_rmb = val;
		break;
	case PW_REG_DISP1_DDREN_RMB:
		pwrctrl->reg_disp1_ddren_rmb = val;
		break;
	case PW_REG_DISP1_EMI_RMB:
		pwrctrl->reg_disp1_emi_rmb = val;
		break;
	case PW_REG_DISP1_INFRA_RMB:
		pwrctrl->reg_disp1_infra_rmb = val;
		break;
	case PW_REG_DISP1_PMIC_RMB:
		pwrctrl->reg_disp1_pmic_rmb = val;
		break;
	case PW_REG_DISP1_SRCCLKENA_MB:
		pwrctrl->reg_disp1_srcclkena_mb = val;
		break;
	case PW_REG_DISP1_VRF18_RMB:
		pwrctrl->reg_disp1_vrf18_rmb = val;
		break;
	case PW_REG_DPM_APSRC_RMB:
		pwrctrl->reg_dpm_apsrc_rmb = val;
		break;
	case PW_REG_DPM_DDREN_RMB:
		pwrctrl->reg_dpm_ddren_rmb = val;
		break;

	/* SPM_SRC_MASK_8 */
	case PW_REG_DPM_EMI_RMB:
		pwrctrl->reg_dpm_emi_rmb = val;
		break;
	case PW_REG_DPM_INFRA_RMB:
		pwrctrl->reg_dpm_infra_rmb = val;
		break;
	case PW_REG_DPM_PMIC_RMB:
		pwrctrl->reg_dpm_pmic_rmb = val;
		break;
	case PW_REG_DPM_SRCCLKENA_MB:
		pwrctrl->reg_dpm_srcclkena_mb = val;
		break;
	case PW_REG_DPM_VCORE_RMB:
		pwrctrl->reg_dpm_vcore_rmb = val;
		break;
	case PW_REG_DPM_VRF18_RMB:
		pwrctrl->reg_dpm_vrf18_rmb = val;
		break;
	case PW_REG_DPMAIF_APSRC_RMB:
		pwrctrl->reg_dpmaif_apsrc_rmb = val;
		break;
	case PW_REG_DPMAIF_DDREN_RMB:
		pwrctrl->reg_dpmaif_ddren_rmb = val;
		break;
	case PW_REG_DPMAIF_EMI_RMB:
		pwrctrl->reg_dpmaif_emi_rmb = val;
		break;
	case PW_REG_DPMAIF_INFRA_RMB:
		pwrctrl->reg_dpmaif_infra_rmb = val;
		break;
	case PW_REG_DPMAIF_PMIC_RMB:
		pwrctrl->reg_dpmaif_pmic_rmb = val;
		break;
	case PW_REG_DPMAIF_SRCCLKENA_MB:
		pwrctrl->reg_dpmaif_srcclkena_mb = val;
		break;
	case PW_REG_DPMAIF_VCORE_RMB:
		pwrctrl->reg_dpmaif_vcore_rmb = val;
		break;
	case PW_REG_DPMAIF_VRF18_RMB:
		pwrctrl->reg_dpmaif_vrf18_rmb = val;
		break;

	/* SPM_SRC_MASK_9 */
	case PW_REG_DVFSRC_LEVEL_RMB:
		pwrctrl->reg_dvfsrc_level_rmb = val;
		break;
	case PW_REG_EMISYS_APSRC_RMB:
		pwrctrl->reg_emisys_apsrc_rmb = val;
		break;
	case PW_REG_EMISYS_DDREN_RMB:
		pwrctrl->reg_emisys_ddren_rmb = val;
		break;
	case PW_REG_EMISYS_EMI_RMB:
		pwrctrl->reg_emisys_emi_rmb = val;
		break;
	case PW_REG_EMISYS_INFRA_RMB:
		pwrctrl->reg_emisys_infra_rmb = val;
		break;
	case PW_REG_EMISYS_PMIC_RMB:
		pwrctrl->reg_emisys_pmic_rmb = val;
		break;
	case PW_REG_EMISYS_SRCCLKENA_MB:
		pwrctrl->reg_emisys_srcclkena_mb = val;
		break;
	case PW_REG_EMISYS_VCORE_RMB:
		pwrctrl->reg_emisys_vcore_rmb = val;
		break;
	case PW_REG_EMISYS_VRF18_RMB:
		pwrctrl->reg_emisys_vrf18_rmb = val;
		break;
	case PW_REG_GCE_APSRC_RMB:
		pwrctrl->reg_gce_apsrc_rmb = val;
		break;
	case PW_REG_GCE_DDREN_RMB:
		pwrctrl->reg_gce_ddren_rmb = val;
		break;
	case PW_REG_GCE_EMI_RMB:
		pwrctrl->reg_gce_emi_rmb = val;
		break;
	case PW_REG_GCE_INFRA_RMB:
		pwrctrl->reg_gce_infra_rmb = val;
		break;
	case PW_REG_GCE_PMIC_RMB:
		pwrctrl->reg_gce_pmic_rmb = val;
		break;
	case PW_REG_GCE_SRCCLKENA_MB:
		pwrctrl->reg_gce_srcclkena_mb = val;
		break;
	case PW_REG_GCE_VCORE_RMB:
		pwrctrl->reg_gce_vcore_rmb = val;
		break;
	case PW_REG_GCE_VRF18_RMB:
		pwrctrl->reg_gce_vrf18_rmb = val;
		break;
	case PW_REG_GPUEB_APSRC_RMB:
		pwrctrl->reg_gpueb_apsrc_rmb = val;
		break;
	case PW_REG_GPUEB_DDREN_RMB:
		pwrctrl->reg_gpueb_ddren_rmb = val;
		break;
	case PW_REG_GPUEB_EMI_RMB:
		pwrctrl->reg_gpueb_emi_rmb = val;
		break;
	case PW_REG_GPUEB_INFRA_RMB:
		pwrctrl->reg_gpueb_infra_rmb = val;
		break;
	case PW_REG_GPUEB_PMIC_RMB:
		pwrctrl->reg_gpueb_pmic_rmb = val;
		break;
	case PW_REG_GPUEB_SRCCLKENA_MB:
		pwrctrl->reg_gpueb_srcclkena_mb = val;
		break;
	case PW_REG_GPUEB_VCORE_RMB:
		pwrctrl->reg_gpueb_vcore_rmb = val;
		break;
	case PW_REG_GPUEB_VRF18_RMB:
		pwrctrl->reg_gpueb_vrf18_rmb = val;
		break;
	case PW_REG_HWCCF_APSRC_RMB:
		pwrctrl->reg_hwccf_apsrc_rmb = val;
		break;
	case PW_REG_HWCCF_DDREN_RMB:
		pwrctrl->reg_hwccf_ddren_rmb = val;
		break;
	case PW_REG_HWCCF_EMI_RMB:
		pwrctrl->reg_hwccf_emi_rmb = val;
		break;
	case PW_REG_HWCCF_INFRA_RMB:
		pwrctrl->reg_hwccf_infra_rmb = val;
		break;
	case PW_REG_HWCCF_PMIC_RMB:
		pwrctrl->reg_hwccf_pmic_rmb = val;
		break;
	case PW_REG_HWCCF_SRCCLKENA_MB:
		pwrctrl->reg_hwccf_srcclkena_mb = val;
		break;
	case PW_REG_HWCCF_VCORE_RMB:
		pwrctrl->reg_hwccf_vcore_rmb = val;
		break;

	/* SPM_SRC_MASK_10 */
	case PW_REG_HWCCF_VRF18_RMB:
		pwrctrl->reg_hwccf_vrf18_rmb = val;
		break;
	case PW_REG_IMG_APSRC_RMB:
		pwrctrl->reg_img_apsrc_rmb = val;
		break;
	case PW_REG_IMG_DDREN_RMB:
		pwrctrl->reg_img_ddren_rmb = val;
		break;
	case PW_REG_IMG_EMI_RMB:
		pwrctrl->reg_img_emi_rmb = val;
		break;
	case PW_REG_IMG_INFRA_RMB:
		pwrctrl->reg_img_infra_rmb = val;
		break;
	case PW_REG_IMG_PMIC_RMB:
		pwrctrl->reg_img_pmic_rmb = val;
		break;
	case PW_REG_IMG_SRCCLKENA_MB:
		pwrctrl->reg_img_srcclkena_mb = val;
		break;
	case PW_REG_IMG_VRF18_RMB:
		pwrctrl->reg_img_vrf18_rmb = val;
		break;
	case PW_REG_INFRASYS_APSRC_RMB:
		pwrctrl->reg_infrasys_apsrc_rmb = val;
		break;
	case PW_REG_INFRASYS_DDREN_RMB:
		pwrctrl->reg_infrasys_ddren_rmb = val;
		break;
	case PW_REG_INFRASYS_EMI_RMB:
		pwrctrl->reg_infrasys_emi_rmb = val;
		break;
	case PW_REG_INFRASYS_INFRA_RMB:
		pwrctrl->reg_infrasys_infra_rmb = val;
		break;
	case PW_REG_INFRASYS_PMIC_RMB:
		pwrctrl->reg_infrasys_pmic_rmb = val;
		break;
	case PW_REG_INFRASYS_SRCCLKENA_MB:
		pwrctrl->reg_infrasys_srcclkena_mb = val;
		break;
	case PW_REG_INFRASYS_VCORE_RMB:
		pwrctrl->reg_infrasys_vcore_rmb = val;
		break;
	case PW_REG_INFRASYS_VRF18_RMB:
		pwrctrl->reg_infrasys_vrf18_rmb = val;
		break;
	case PW_REG_IPIC_INFRA_RMB:
		pwrctrl->reg_ipic_infra_rmb = val;
		break;
	case PW_REG_IPIC_VRF18_RMB:
		pwrctrl->reg_ipic_vrf18_rmb = val;
		break;
	case PW_REG_MCU_APSRC_RMB:
		pwrctrl->reg_mcu_apsrc_rmb = val;
		break;
	case PW_REG_MCU_DDREN_RMB:
		pwrctrl->reg_mcu_ddren_rmb = val;
		break;
	case PW_REG_MCU_EMI_RMB:
		pwrctrl->reg_mcu_emi_rmb = val;
		break;
	case PW_REG_MCU_INFRA_RMB:
		pwrctrl->reg_mcu_infra_rmb = val;
		break;
	case PW_REG_MCU_PMIC_RMB:
		pwrctrl->reg_mcu_pmic_rmb = val;
		break;
	case PW_REG_MCU_SRCCLKENA_MB:
		pwrctrl->reg_mcu_srcclkena_mb = val;
		break;
	case PW_REG_MCU_VCORE_RMB:
		pwrctrl->reg_mcu_vcore_rmb = val;
		break;
	case PW_REG_MCU_VRF18_RMB:
		pwrctrl->reg_mcu_vrf18_rmb = val;
		break;
	case PW_REG_MD_APSRC_RMB:
		pwrctrl->reg_md_apsrc_rmb = val;
		break;
	case PW_REG_MD_DDREN_RMB:
		pwrctrl->reg_md_ddren_rmb = val;
		break;
	case PW_REG_MD_EMI_RMB:
		pwrctrl->reg_md_emi_rmb = val;
		break;
	case PW_REG_MD_INFRA_RMB:
		pwrctrl->reg_md_infra_rmb = val;
		break;
	case PW_REG_MD_PMIC_RMB:
		pwrctrl->reg_md_pmic_rmb = val;
		break;
	case PW_REG_MD_SRCCLKENA_MB:
		pwrctrl->reg_md_srcclkena_mb = val;
		break;

	/* SPM_SRC_MASK_11 */
	case PW_REG_MD_SRCCLKENA1_MB:
		pwrctrl->reg_md_srcclkena1_mb = val;
		break;
	case PW_REG_MD_VCORE_RMB:
		pwrctrl->reg_md_vcore_rmb = val;
		break;
	case PW_REG_MD_VRF18_RMB:
		pwrctrl->reg_md_vrf18_rmb = val;
		break;
	case PW_REG_MM_PROC_APSRC_RMB:
		pwrctrl->reg_mm_proc_apsrc_rmb = val;
		break;
	case PW_REG_MM_PROC_DDREN_RMB:
		pwrctrl->reg_mm_proc_ddren_rmb = val;
		break;
	case PW_REG_MM_PROC_EMI_RMB:
		pwrctrl->reg_mm_proc_emi_rmb = val;
		break;
	case PW_REG_MM_PROC_INFRA_RMB:
		pwrctrl->reg_mm_proc_infra_rmb = val;
		break;
	case PW_REG_MM_PROC_PMIC_RMB:
		pwrctrl->reg_mm_proc_pmic_rmb = val;
		break;
	case PW_REG_MM_PROC_SRCCLKENA_MB:
		pwrctrl->reg_mm_proc_srcclkena_mb = val;
		break;
	case PW_REG_MM_PROC_VCORE_RMB:
		pwrctrl->reg_mm_proc_vcore_rmb = val;
		break;
	case PW_REG_MM_PROC_VRF18_RMB:
		pwrctrl->reg_mm_proc_vrf18_rmb = val;
		break;
	case PW_REG_MML0_APSRC_RMB:
		pwrctrl->reg_mml0_apsrc_rmb = val;
		break;
	case PW_REG_MML0_DDREN_RMB:
		pwrctrl->reg_mml0_ddren_rmb = val;
		break;
	case PW_REG_MML0_EMI_RMB:
		pwrctrl->reg_mml0_emi_rmb = val;
		break;
	case PW_REG_MML0_INFRA_RMB:
		pwrctrl->reg_mml0_infra_rmb = val;
		break;
	case PW_REG_MML0_PMIC_RMB:
		pwrctrl->reg_mml0_pmic_rmb = val;
		break;
	case PW_REG_MML0_SRCCLKENA_MB:
		pwrctrl->reg_mml0_srcclkena_mb = val;
		break;
	case PW_REG_MML0_VRF18_RMB:
		pwrctrl->reg_mml0_vrf18_rmb = val;
		break;
	case PW_REG_MML1_APSRC_RMB:
		pwrctrl->reg_mml1_apsrc_rmb = val;
		break;
	case PW_REG_MML1_DDREN_RMB:
		pwrctrl->reg_mml1_ddren_rmb = val;
		break;
	case PW_REG_MML1_EMI_RMB:
		pwrctrl->reg_mml1_emi_rmb = val;
		break;
	case PW_REG_MML1_INFRA_RMB:
		pwrctrl->reg_mml1_infra_rmb = val;
		break;
	case PW_REG_MML1_PMIC_RMB:
		pwrctrl->reg_mml1_pmic_rmb = val;
		break;
	case PW_REG_MML1_SRCCLKENA_MB:
		pwrctrl->reg_mml1_srcclkena_mb = val;
		break;
	case PW_REG_MML1_VRF18_RMB:
		pwrctrl->reg_mml1_vrf18_rmb = val;
		break;
	case PW_REG_OVL0_APSRC_RMB:
		pwrctrl->reg_ovl0_apsrc_rmb = val;
		break;
	case PW_REG_OVL0_DDREN_RMB:
		pwrctrl->reg_ovl0_ddren_rmb = val;
		break;
	case PW_REG_OVL0_EMI_RMB:
		pwrctrl->reg_ovl0_emi_rmb = val;
		break;
	case PW_REG_OVL0_INFRA_RMB:
		pwrctrl->reg_ovl0_infra_rmb = val;
		break;
	case PW_REG_OVL0_PMIC_RMB:
		pwrctrl->reg_ovl0_pmic_rmb = val;
		break;
	case PW_REG_OVL0_SRCCLKENA_MB:
		pwrctrl->reg_ovl0_srcclkena_mb = val;
		break;
	case PW_REG_OVL0_VRF18_RMB:
		pwrctrl->reg_ovl0_vrf18_rmb = val;
		break;

	/* SPM_SRC_MASK_12 */
	case PW_REG_OVL1_APSRC_RMB:
		pwrctrl->reg_ovl1_apsrc_rmb = val;
		break;
	case PW_REG_OVL1_DDREN_RMB:
		pwrctrl->reg_ovl1_ddren_rmb = val;
		break;
	case PW_REG_OVL1_EMI_RMB:
		pwrctrl->reg_ovl1_emi_rmb = val;
		break;
	case PW_REG_OVL1_INFRA_RMB:
		pwrctrl->reg_ovl1_infra_rmb = val;
		break;
	case PW_REG_OVL1_PMIC_RMB:
		pwrctrl->reg_ovl1_pmic_rmb = val;
		break;
	case PW_REG_OVL1_SRCCLKENA_MB:
		pwrctrl->reg_ovl1_srcclkena_mb = val;
		break;
	case PW_REG_OVL1_VRF18_RMB:
		pwrctrl->reg_ovl1_vrf18_rmb = val;
		break;
	case PW_REG_PCIE0_APSRC_RMB:
		pwrctrl->reg_pcie0_apsrc_rmb = val;
		break;
	case PW_REG_PCIE0_DDREN_RMB:
		pwrctrl->reg_pcie0_ddren_rmb = val;
		break;
	case PW_REG_PCIE0_EMI_RMB:
		pwrctrl->reg_pcie0_emi_rmb = val;
		break;
	case PW_REG_PCIE0_INFRA_RMB:
		pwrctrl->reg_pcie0_infra_rmb = val;
		break;
	case PW_REG_PCIE0_PMIC_RMB:
		pwrctrl->reg_pcie0_pmic_rmb = val;
		break;
	case PW_REG_PCIE0_SRCCLKENA_MB:
		pwrctrl->reg_pcie0_srcclkena_mb = val;
		break;
	case PW_REG_PCIE0_VCORE_RMB:
		pwrctrl->reg_pcie0_vcore_rmb = val;
		break;
	case PW_REG_PCIE0_VRF18_RMB:
		pwrctrl->reg_pcie0_vrf18_rmb = val;
		break;
	case PW_REG_PCIE1_APSRC_RMB:
		pwrctrl->reg_pcie1_apsrc_rmb = val;
		break;
	case PW_REG_PCIE1_DDREN_RMB:
		pwrctrl->reg_pcie1_ddren_rmb = val;
		break;
	case PW_REG_PCIE1_EMI_RMB:
		pwrctrl->reg_pcie1_emi_rmb = val;
		break;
	case PW_REG_PCIE1_INFRA_RMB:
		pwrctrl->reg_pcie1_infra_rmb = val;
		break;
	case PW_REG_PCIE1_PMIC_RMB:
		pwrctrl->reg_pcie1_pmic_rmb = val;
		break;
	case PW_REG_PCIE1_SRCCLKENA_MB:
		pwrctrl->reg_pcie1_srcclkena_mb = val;
		break;
	case PW_REG_PCIE1_VCORE_RMB:
		pwrctrl->reg_pcie1_vcore_rmb = val;
		break;
	case PW_REG_PCIE1_VRF18_RMB:
		pwrctrl->reg_pcie1_vrf18_rmb = val;
		break;
	case PW_REG_PERISYS_APSRC_RMB:
		pwrctrl->reg_perisys_apsrc_rmb = val;
		break;
	case PW_REG_PERISYS_DDREN_RMB:
		pwrctrl->reg_perisys_ddren_rmb = val;
		break;
	case PW_REG_PERISYS_EMI_RMB:
		pwrctrl->reg_perisys_emi_rmb = val;
		break;
	case PW_REG_PERISYS_INFRA_RMB:
		pwrctrl->reg_perisys_infra_rmb = val;
		break;
	case PW_REG_PERISYS_PMIC_RMB:
		pwrctrl->reg_perisys_pmic_rmb = val;
		break;
	case PW_REG_PERISYS_SRCCLKENA_MB:
		pwrctrl->reg_perisys_srcclkena_mb = val;
		break;
	case PW_REG_PERISYS_VCORE_RMB:
		pwrctrl->reg_perisys_vcore_rmb = val;
		break;
	case PW_REG_PERISYS_VRF18_RMB:
		pwrctrl->reg_perisys_vrf18_rmb = val;
		break;
	case PW_REG_PMSR_APSRC_RMB:
		pwrctrl->reg_pmsr_apsrc_rmb = val;
		break;

	/* SPM_SRC_MASK_13 */
	case PW_REG_PMSR_DDREN_RMB:
		pwrctrl->reg_pmsr_ddren_rmb = val;
		break;
	case PW_REG_PMSR_EMI_RMB:
		pwrctrl->reg_pmsr_emi_rmb = val;
		break;
	case PW_REG_PMSR_INFRA_RMB:
		pwrctrl->reg_pmsr_infra_rmb = val;
		break;
	case PW_REG_PMSR_PMIC_RMB:
		pwrctrl->reg_pmsr_pmic_rmb = val;
		break;
	case PW_REG_PMSR_SRCCLKENA_MB:
		pwrctrl->reg_pmsr_srcclkena_mb = val;
		break;
	case PW_REG_PMSR_VCORE_RMB:
		pwrctrl->reg_pmsr_vcore_rmb = val;
		break;
	case PW_REG_PMSR_VRF18_RMB:
		pwrctrl->reg_pmsr_vrf18_rmb = val;
		break;
	case PW_REG_SCP_APSRC_RMB:
		pwrctrl->reg_scp_apsrc_rmb = val;
		break;
	case PW_REG_SCP_DDREN_RMB:
		pwrctrl->reg_scp_ddren_rmb = val;
		break;
	case PW_REG_SCP_EMI_RMB:
		pwrctrl->reg_scp_emi_rmb = val;
		break;
	case PW_REG_SCP_INFRA_RMB:
		pwrctrl->reg_scp_infra_rmb = val;
		break;
	case PW_REG_SCP_PMIC_RMB:
		pwrctrl->reg_scp_pmic_rmb = val;
		break;
	case PW_REG_SCP_SRCCLKENA_MB:
		pwrctrl->reg_scp_srcclkena_mb = val;
		break;
	case PW_REG_SCP_VCORE_RMB:
		pwrctrl->reg_scp_vcore_rmb = val;
		break;
	case PW_REG_SCP_VRF18_RMB:
		pwrctrl->reg_scp_vrf18_rmb = val;
		break;
	case PW_REG_SPU_HWR_APSRC_RMB:
		pwrctrl->reg_spu_hwr_apsrc_rmb = val;
		break;
	case PW_REG_SPU_HWR_DDREN_RMB:
		pwrctrl->reg_spu_hwr_ddren_rmb = val;
		break;
	case PW_REG_SPU_HWR_EMI_RMB:
		pwrctrl->reg_spu_hwr_emi_rmb = val;
		break;
	case PW_REG_SPU_HWR_INFRA_RMB:
		pwrctrl->reg_spu_hwr_infra_rmb = val;
		break;
	case PW_REG_SPU_HWR_PMIC_RMB:
		pwrctrl->reg_spu_hwr_pmic_rmb = val;
		break;
	case PW_REG_SPU_HWR_SRCCLKENA_MB:
		pwrctrl->reg_spu_hwr_srcclkena_mb = val;
		break;
	case PW_REG_SPU_HWR_VCORE_RMB:
		pwrctrl->reg_spu_hwr_vcore_rmb = val;
		break;
	case PW_REG_SPU_HWR_VRF18_RMB:
		pwrctrl->reg_spu_hwr_vrf18_rmb = val;
		break;
	case PW_REG_SPU_ISE_APSRC_RMB:
		pwrctrl->reg_spu_ise_apsrc_rmb = val;
		break;
	case PW_REG_SPU_ISE_DDREN_RMB:
		pwrctrl->reg_spu_ise_ddren_rmb = val;
		break;
	case PW_REG_SPU_ISE_EMI_RMB:
		pwrctrl->reg_spu_ise_emi_rmb = val;
		break;
	case PW_REG_SPU_ISE_INFRA_RMB:
		pwrctrl->reg_spu_ise_infra_rmb = val;
		break;
	case PW_REG_SPU_ISE_PMIC_RMB:
		pwrctrl->reg_spu_ise_pmic_rmb = val;
		break;
	case PW_REG_SPU_ISE_SRCCLKENA_MB:
		pwrctrl->reg_spu_ise_srcclkena_mb = val;
		break;
	case PW_REG_SPU_ISE_VCORE_RMB:
		pwrctrl->reg_spu_ise_vcore_rmb = val;
		break;
	case PW_REG_SPU_ISE_VRF18_RMB:
		pwrctrl->reg_spu_ise_vrf18_rmb = val;
		break;

	/* SPM_SRC_MASK_14 */
	case PW_REG_SRCCLKENI_INFRA_RMB:
		pwrctrl->reg_srcclkeni_infra_rmb = val;
		break;
	case PW_REG_SRCCLKENI_PMIC_RMB:
		pwrctrl->reg_srcclkeni_pmic_rmb = val;
		break;
	case PW_REG_SRCCLKENI_SRCCLKENA_MB:
		pwrctrl->reg_srcclkeni_srcclkena_mb = val;
		break;
	case PW_REG_SRCCLKENI_VCORE_RMB:
		pwrctrl->reg_srcclkeni_vcore_rmb = val;
		break;
	case PW_REG_SSPM_APSRC_RMB:
		pwrctrl->reg_sspm_apsrc_rmb = val;
		break;
	case PW_REG_SSPM_DDREN_RMB:
		pwrctrl->reg_sspm_ddren_rmb = val;
		break;
	case PW_REG_SSPM_EMI_RMB:
		pwrctrl->reg_sspm_emi_rmb = val;
		break;
	case PW_REG_SSPM_INFRA_RMB:
		pwrctrl->reg_sspm_infra_rmb = val;
		break;
	case PW_REG_SSPM_PMIC_RMB:
		pwrctrl->reg_sspm_pmic_rmb = val;
		break;
	case PW_REG_SSPM_SRCCLKENA_MB:
		pwrctrl->reg_sspm_srcclkena_mb = val;
		break;
	case PW_REG_SSPM_VRF18_RMB:
		pwrctrl->reg_sspm_vrf18_rmb = val;
		break;
	case PW_REG_SSRSYS_APSRC_RMB:
		pwrctrl->reg_ssrsys_apsrc_rmb = val;
		break;
	case PW_REG_SSRSYS_DDREN_RMB:
		pwrctrl->reg_ssrsys_ddren_rmb = val;
		break;
	case PW_REG_SSRSYS_EMI_RMB:
		pwrctrl->reg_ssrsys_emi_rmb = val;
		break;
	case PW_REG_SSRSYS_INFRA_RMB:
		pwrctrl->reg_ssrsys_infra_rmb = val;
		break;
	case PW_REG_SSRSYS_PMIC_RMB:
		pwrctrl->reg_ssrsys_pmic_rmb = val;
		break;
	case PW_REG_SSRSYS_SRCCLKENA_MB:
		pwrctrl->reg_ssrsys_srcclkena_mb = val;
		break;
	case PW_REG_SSRSYS_VCORE_RMB:
		pwrctrl->reg_ssrsys_vcore_rmb = val;
		break;
	case PW_REG_SSRSYS_VRF18_RMB:
		pwrctrl->reg_ssrsys_vrf18_rmb = val;
		break;
	case PW_REG_SSUSB_APSRC_RMB:
		pwrctrl->reg_ssusb_apsrc_rmb = val;
		break;
	case PW_REG_SSUSB_DDREN_RMB:
		pwrctrl->reg_ssusb_ddren_rmb = val;
		break;
	case PW_REG_SSUSB_EMI_RMB:
		pwrctrl->reg_ssusb_emi_rmb = val;
		break;
	case PW_REG_SSUSB_INFRA_RMB:
		pwrctrl->reg_ssusb_infra_rmb = val;
		break;
	case PW_REG_SSUSB_PMIC_RMB:
		pwrctrl->reg_ssusb_pmic_rmb = val;
		break;
	case PW_REG_SSUSB_SRCCLKENA_MB:
		pwrctrl->reg_ssusb_srcclkena_mb = val;
		break;
	case PW_REG_SSUSB_VCORE_RMB:
		pwrctrl->reg_ssusb_vcore_rmb = val;
		break;
	case PW_REG_SSUSB_VRF18_RMB:
		pwrctrl->reg_ssusb_vrf18_rmb = val;
		break;
	case PW_REG_UART_HUB_INFRA_RMB:
		pwrctrl->reg_uart_hub_infra_rmb = val;
		break;

	/* SPM_SRC_MASK_15 */
	case PW_REG_UART_HUB_PMIC_RMB:
		pwrctrl->reg_uart_hub_pmic_rmb = val;
		break;
	case PW_REG_UART_HUB_SRCCLKENA_MB:
		pwrctrl->reg_uart_hub_srcclkena_mb = val;
		break;
	case PW_REG_UART_HUB_VCORE_RMB:
		pwrctrl->reg_uart_hub_vcore_rmb = val;
		break;
	case PW_REG_UART_HUB_VRF18_RMB:
		pwrctrl->reg_uart_hub_vrf18_rmb = val;
		break;
	case PW_REG_UFS_APSRC_RMB:
		pwrctrl->reg_ufs_apsrc_rmb = val;
		break;
	case PW_REG_UFS_DDREN_RMB:
		pwrctrl->reg_ufs_ddren_rmb = val;
		break;
	case PW_REG_UFS_EMI_RMB:
		pwrctrl->reg_ufs_emi_rmb = val;
		break;
	case PW_REG_UFS_INFRA_RMB:
		pwrctrl->reg_ufs_infra_rmb = val;
		break;
	case PW_REG_UFS_PMIC_RMB:
		pwrctrl->reg_ufs_pmic_rmb = val;
		break;
	case PW_REG_UFS_SRCCLKENA_MB:
		pwrctrl->reg_ufs_srcclkena_mb = val;
		break;
	case PW_REG_UFS_VCORE_RMB:
		pwrctrl->reg_ufs_vcore_rmb = val;
		break;
	case PW_REG_UFS_VRF18_RMB:
		pwrctrl->reg_ufs_vrf18_rmb = val;
		break;
	case PW_REG_VDEC_APSRC_RMB:
		pwrctrl->reg_vdec_apsrc_rmb = val;
		break;
	case PW_REG_VDEC_DDREN_RMB:
		pwrctrl->reg_vdec_ddren_rmb = val;
		break;
	case PW_REG_VDEC_EMI_RMB:
		pwrctrl->reg_vdec_emi_rmb = val;
		break;
	case PW_REG_VDEC_INFRA_RMB:
		pwrctrl->reg_vdec_infra_rmb = val;
		break;
	case PW_REG_VDEC_PMIC_RMB:
		pwrctrl->reg_vdec_pmic_rmb = val;
		break;
	case PW_REG_VDEC_SRCCLKENA_MB:
		pwrctrl->reg_vdec_srcclkena_mb = val;
		break;
	case PW_REG_VDEC_VRF18_RMB:
		pwrctrl->reg_vdec_vrf18_rmb = val;
		break;
	case PW_REG_VENC_APSRC_RMB:
		pwrctrl->reg_venc_apsrc_rmb = val;
		break;
	case PW_REG_VENC_DDREN_RMB:
		pwrctrl->reg_venc_ddren_rmb = val;
		break;
	case PW_REG_VENC_EMI_RMB:
		pwrctrl->reg_venc_emi_rmb = val;
		break;
	case PW_REG_VENC_INFRA_RMB:
		pwrctrl->reg_venc_infra_rmb = val;
		break;
	case PW_REG_VENC_PMIC_RMB:
		pwrctrl->reg_venc_pmic_rmb = val;
		break;
	case PW_REG_VENC_SRCCLKENA_MB:
		pwrctrl->reg_venc_srcclkena_mb = val;
		break;
	case PW_REG_VENC_VRF18_RMB:
		pwrctrl->reg_venc_vrf18_rmb = val;
		break;
	case PW_REG_VLPCFG_APSRC_RMB:
		pwrctrl->reg_vlpcfg_apsrc_rmb = val;
		break;
	case PW_REG_VLPCFG_DDREN_RMB:
		pwrctrl->reg_vlpcfg_ddren_rmb = val;
		break;
	case PW_REG_VLPCFG_EMI_RMB:
		pwrctrl->reg_vlpcfg_emi_rmb = val;
		break;
	case PW_REG_VLPCFG_INFRA_RMB:
		pwrctrl->reg_vlpcfg_infra_rmb = val;
		break;
	case PW_REG_VLPCFG_PMIC_RMB:
		pwrctrl->reg_vlpcfg_pmic_rmb = val;
		break;
	case PW_REG_VLPCFG_SRCCLKENA_MB:
		pwrctrl->reg_vlpcfg_srcclkena_mb = val;
		break;

	/* SPM_SRC_MASK_16 */
	case PW_REG_VLPCFG_VCORE_RMB:
		pwrctrl->reg_vlpcfg_vcore_rmb = val;
		break;
	case PW_REG_VLPCFG_VRF18_RMB:
		pwrctrl->reg_vlpcfg_vrf18_rmb = val;
		break;
	case PW_REG_VLPCFG1_APSRC_RMB:
		pwrctrl->reg_vlpcfg1_apsrc_rmb = val;
		break;
	case PW_REG_VLPCFG1_DDREN_RMB:
		pwrctrl->reg_vlpcfg1_ddren_rmb = val;
		break;
	case PW_REG_VLPCFG1_EMI_RMB:
		pwrctrl->reg_vlpcfg1_emi_rmb = val;
		break;
	case PW_REG_VLPCFG1_INFRA_RMB:
		pwrctrl->reg_vlpcfg1_infra_rmb = val;
		break;
	case PW_REG_VLPCFG1_PMIC_RMB:
		pwrctrl->reg_vlpcfg1_pmic_rmb = val;
		break;
	case PW_REG_VLPCFG1_SRCCLKENA_MB:
		pwrctrl->reg_vlpcfg1_srcclkena_mb = val;
		break;
	case PW_REG_VLPCFG1_VCORE_RMB:
		pwrctrl->reg_vlpcfg1_vcore_rmb = val;
		break;
	case PW_REG_VLPCFG1_VRF18_RMB:
		pwrctrl->reg_vlpcfg1_vrf18_rmb = val;
		break;

	/* SPM_EVENT_CON_MISC */
	case PW_REG_SRCCLKEN_FAST_RESP:
		pwrctrl->reg_srcclken_fast_resp = val;
		break;
	case PW_REG_CSYSPWRUP_ACK_MASK:
		pwrctrl->reg_csyspwrup_ack_mask = val;
		break;

	/* SPM_SRC_MASK_17 */
	case PW_REG_SPM_SW_VCORE_RMB:
		pwrctrl->reg_spm_sw_vcore_rmb = val;
		break;
	case PW_REG_SPM_SW_PMIC_RMB:
		pwrctrl->reg_spm_sw_pmic_rmb = val;
		break;

	/* SPM_SRC_MASK_18 */
	case PW_REG_SPM_SW_SRCCLKENA_MB:
		pwrctrl->reg_spm_sw_srcclkena_mb = val;
		break;

	/* SPM_WAKE_MASK*/
	case PW_REG_WAKEUP_EVENT_MASK:
		pwrctrl->reg_wake_mask = val;
		break;

	/* SPM_WAKEUP_EVENT_EXT_MASK */
	case PW_REG_EXT_WAKEUP_EVENT_MASK:
		pwrctrl->reg_ext_wake_mask = val;
		break;
	default:
		ERROR("%s: %d is undefined!!!\n", __func__, index);
	}

	mt_lp_rq_get_status(PLAT_RQ_REQ_USAGE, &generic_spm_resource_req);
	__spm_set_power_control(pwrctrl, generic_spm_resource_req.val);
}

/* code gen by spm_pwr_ctrl_atf.pl, need struct pwr_ctrl */
unsigned int load_pwr_ctrl(struct pwr_ctrl *pwrctrl, unsigned int index)
{
	unsigned int val = 0;

	if (!pwrctrl)
		return 0;

	switch (index) {
	case PW_PCM_FLAGS:
		val = pwrctrl->pcm_flags;
		break;
	case PW_PCM_FLAGS_CUST:
		val = pwrctrl->pcm_flags_cust;
		break;
	case PW_PCM_FLAGS_CUST_SET:
		val = pwrctrl->pcm_flags_cust_set;
		break;
	case PW_PCM_FLAGS_CUST_CLR:
		val = pwrctrl->pcm_flags_cust_clr;
		break;
	case PW_PCM_FLAGS1:
		val = pwrctrl->pcm_flags1;
		break;
	case PW_PCM_FLAGS1_CUST:
		val = pwrctrl->pcm_flags1_cust;
		break;
	case PW_PCM_FLAGS1_CUST_SET:
		val = pwrctrl->pcm_flags1_cust_set;
		break;
	case PW_PCM_FLAGS1_CUST_CLR:
		val = pwrctrl->pcm_flags1_cust_clr;
		break;
	case PW_TIMER_VAL:
		val = pwrctrl->timer_val;
		break;
	case PW_TIMER_VAL_CUST:
		val = pwrctrl->timer_val_cust;
		break;
	case PW_TIMER_VAL_RAMP_EN:
		val = pwrctrl->timer_val_ramp_en;
		break;
	case PW_TIMER_VAL_RAMP_EN_SEC:
		val = pwrctrl->timer_val_ramp_en_sec;
		break;
	case PW_WAKE_SRC:
		val = pwrctrl->wake_src;
		break;
	case PW_WAKE_SRC_CUST:
		val = pwrctrl->wake_src_cust;
		break;
	case PW_WDT_DISABLE:
		val = pwrctrl->wdt_disable;
		break;

	/* SPM_SRC_REQ */
	case PW_REG_SPM_ADSP_MAILBOX_REQ:
		val = pwrctrl->reg_spm_adsp_mailbox_req;
		break;
	case PW_REG_SPM_APSRC_REQ:
		val = pwrctrl->reg_spm_apsrc_req;
		break;
	case PW_REG_SPM_DDREN_REQ:
		val = pwrctrl->reg_spm_ddren_req;
		break;
	case PW_REG_SPM_DVFS_REQ:
		val = pwrctrl->reg_spm_dvfs_req;
		break;
	case PW_REG_SPM_EMI_REQ:
		val = pwrctrl->reg_spm_emi_req;
		break;
	case PW_REG_SPM_F26M_REQ:
		val = pwrctrl->reg_spm_f26m_req;
		break;
	case PW_REG_SPM_INFRA_REQ:
		val = pwrctrl->reg_spm_infra_req;
		break;
	case PW_REG_SPM_PMIC_REQ:
		val = pwrctrl->reg_spm_pmic_req;
		break;
	case PW_REG_SPM_SCP_MAILBOX_REQ:
		val = pwrctrl->reg_spm_scp_mailbox_req;
		break;
	case PW_REG_SPM_SSPM_MAILBOX_REQ:
		val = pwrctrl->reg_spm_sspm_mailbox_req;
		break;
	case PW_REG_SPM_SW_MAILBOX_REQ:
		val = pwrctrl->reg_spm_sw_mailbox_req;
		break;
	case PW_REG_SPM_VCORE_REQ:
		val = pwrctrl->reg_spm_vcore_req;
		break;
	case PW_REG_SPM_VRF18_REQ:
		val = pwrctrl->reg_spm_vrf18_req;
		break;

	/* SPM_SRC_MASK_0 */
	case PW_REG_APIFR_APSRC_RMB:
		val = pwrctrl->reg_apifr_apsrc_rmb;
		break;
	case PW_REG_APIFR_DDREN_RMB:
		val = pwrctrl->reg_apifr_ddren_rmb;
		break;
	case PW_REG_APIFR_EMI_RMB:
		val = pwrctrl->reg_apifr_emi_rmb;
		break;
	case PW_REG_APIFR_INFRA_RMB:
		val = pwrctrl->reg_apifr_infra_rmb;
		break;
	case PW_REG_APIFR_PMIC_RMB:
		val = pwrctrl->reg_apifr_pmic_rmb;
		break;
	case PW_REG_APIFR_SRCCLKENA_MB:
		val = pwrctrl->reg_apifr_srcclkena_mb;
		break;
	case PW_REG_APIFR_VCORE_RMB:
		val = pwrctrl->reg_apifr_vcore_rmb;
		break;
	case PW_REG_APIFR_VRF18_RMB:
		val = pwrctrl->reg_apifr_vrf18_rmb;
		break;
	case PW_REG_APU_APSRC_RMB:
		val = pwrctrl->reg_apu_apsrc_rmb;
		break;
	case PW_REG_APU_DDREN_RMB:
		val = pwrctrl->reg_apu_ddren_rmb;
		break;
	case PW_REG_APU_EMI_RMB:
		val = pwrctrl->reg_apu_emi_rmb;
		break;
	case PW_REG_APU_INFRA_RMB:
		val = pwrctrl->reg_apu_infra_rmb;
		break;
	case PW_REG_APU_PMIC_RMB:
		val = pwrctrl->reg_apu_pmic_rmb;
		break;
	case PW_REG_APU_SRCCLKENA_MB:
		val = pwrctrl->reg_apu_srcclkena_mb;
		break;
	case PW_REG_APU_VCORE_RMB:
		val = pwrctrl->reg_apu_vcore_rmb;
		break;
	case PW_REG_APU_VRF18_RMB:
		val = pwrctrl->reg_apu_vrf18_rmb;
		break;
	case PW_REG_AUDIO_APSRC_RMB:
		val = pwrctrl->reg_audio_apsrc_rmb;
		break;
	case PW_REG_AUDIO_DDREN_RMB:
		val = pwrctrl->reg_audio_ddren_rmb;
		break;
	case PW_REG_AUDIO_EMI_RMB:
		val = pwrctrl->reg_audio_emi_rmb;
		break;
	case PW_REG_AUDIO_INFRA_RMB:
		val = pwrctrl->reg_audio_infra_rmb;
		break;
	case PW_REG_AUDIO_PMIC_RMB:
		val = pwrctrl->reg_audio_pmic_rmb;
		break;
	case PW_REG_AUDIO_SRCCLKENA_MB:
		val = pwrctrl->reg_audio_srcclkena_mb;
		break;
	case PW_REG_AUDIO_VCORE_RMB:
		val = pwrctrl->reg_audio_vcore_rmb;
		break;
	case PW_REG_AUDIO_VRF18_RMB:
		val = pwrctrl->reg_audio_vrf18_rmb;
		break;

	/* SPM_SRC_MASK_1 */
	case PW_REG_AUDIO_DSP_APSRC_RMB:
		val = pwrctrl->reg_audio_dsp_apsrc_rmb;
		break;
	case PW_REG_AUDIO_DSP_DDREN_RMB:
		val = pwrctrl->reg_audio_dsp_ddren_rmb;
		break;
	case PW_REG_AUDIO_DSP_EMI_RMB:
		val = pwrctrl->reg_audio_dsp_emi_rmb;
		break;
	case PW_REG_AUDIO_DSP_INFRA_RMB:
		val = pwrctrl->reg_audio_dsp_infra_rmb;
		break;
	case PW_REG_AUDIO_DSP_PMIC_RMB:
		val = pwrctrl->reg_audio_dsp_pmic_rmb;
		break;
	case PW_REG_AUDIO_DSP_SRCCLKENA_MB:
		val = pwrctrl->reg_audio_dsp_srcclkena_mb;
		break;
	case PW_REG_AUDIO_DSP_VCORE_RMB:
		val = pwrctrl->reg_audio_dsp_vcore_rmb;
		break;
	case PW_REG_AUDIO_DSP_VRF18_RMB:
		val = pwrctrl->reg_audio_dsp_vrf18_rmb;
		break;
	case PW_REG_CAM_APSRC_RMB:
		val = pwrctrl->reg_cam_apsrc_rmb;
		break;
	case PW_REG_CAM_DDREN_RMB:
		val = pwrctrl->reg_cam_ddren_rmb;
		break;
	case PW_REG_CAM_EMI_RMB:
		val = pwrctrl->reg_cam_emi_rmb;
		break;
	case PW_REG_CAM_INFRA_RMB:
		val = pwrctrl->reg_cam_infra_rmb;
		break;
	case PW_REG_CAM_PMIC_RMB:
		val = pwrctrl->reg_cam_pmic_rmb;
		break;
	case PW_REG_CAM_SRCCLKENA_MB:
		val = pwrctrl->reg_cam_srcclkena_mb;
		break;
	case PW_REG_CAM_VRF18_RMB:
		val = pwrctrl->reg_cam_vrf18_rmb;
		break;
	case PW_REG_CCIF_APSRC_RMB:
		val = pwrctrl->reg_ccif_apsrc_rmb;
		break;

	/* SPM_SRC_MASK_2 */
	case PW_REG_CCIF_EMI_RMB:
		val = pwrctrl->reg_ccif_emi_rmb;
		break;
	case PW_REG_CCIF_INFRA_RMB:
		val = pwrctrl->reg_ccif_infra_rmb;
		break;

	/* SPM_SRC_MASK_3 */
	case PW_REG_CCIF_PMIC_RMB:
		val = pwrctrl->reg_ccif_pmic_rmb;
		break;
	case PW_REG_CCIF_SRCCLKENA_MB:
		val = pwrctrl->reg_ccif_srcclkena_mb;
		break;

	/* SPM_SRC_MASK_4 */
	case PW_REG_CCIF_VCORE_RMB:
		val = pwrctrl->reg_ccif_vcore_rmb;
		break;
	case PW_REG_CCIF_VRF18_RMB:
		val = pwrctrl->reg_ccif_vrf18_rmb;
		break;
	case PW_REG_CCU_APSRC_RMB:
		val = pwrctrl->reg_ccu_apsrc_rmb;
		break;
	case PW_REG_CCU_DDREN_RMB:
		val = pwrctrl->reg_ccu_ddren_rmb;
		break;
	case PW_REG_CCU_EMI_RMB:
		val = pwrctrl->reg_ccu_emi_rmb;
		break;
	case PW_REG_CCU_INFRA_RMB:
		val = pwrctrl->reg_ccu_infra_rmb;
		break;
	case PW_REG_CCU_PMIC_RMB:
		val = pwrctrl->reg_ccu_pmic_rmb;
		break;
	case PW_REG_CCU_SRCCLKENA_MB:
		val = pwrctrl->reg_ccu_srcclkena_mb;
		break;
	case PW_REG_CCU_VRF18_RMB:
		val = pwrctrl->reg_ccu_vrf18_rmb;
		break;
	case PW_REG_CG_CHECK_APSRC_RMB:
		val = pwrctrl->reg_cg_check_apsrc_rmb;
		break;

	/* SPM_SRC_MASK_5 */
	case PW_REG_CG_CHECK_DDREN_RMB:
		val = pwrctrl->reg_cg_check_ddren_rmb;
		break;
	case PW_REG_CG_CHECK_EMI_RMB:
		val = pwrctrl->reg_cg_check_emi_rmb;
		break;
	case PW_REG_CG_CHECK_INFRA_RMB:
		val = pwrctrl->reg_cg_check_infra_rmb;
		break;
	case PW_REG_CG_CHECK_PMIC_RMB:
		val = pwrctrl->reg_cg_check_pmic_rmb;
		break;
	case PW_REG_CG_CHECK_SRCCLKENA_MB:
		val = pwrctrl->reg_cg_check_srcclkena_mb;
		break;
	case PW_REG_CG_CHECK_VCORE_RMB:
		val = pwrctrl->reg_cg_check_vcore_rmb;
		break;
	case PW_REG_CG_CHECK_VRF18_RMB:
		val = pwrctrl->reg_cg_check_vrf18_rmb;
		break;
	case PW_REG_CKSYS_APSRC_RMB:
		val = pwrctrl->reg_cksys_apsrc_rmb;
		break;
	case PW_REG_CKSYS_DDREN_RMB:
		val = pwrctrl->reg_cksys_ddren_rmb;
		break;
	case PW_REG_CKSYS_EMI_RMB:
		val = pwrctrl->reg_cksys_emi_rmb;
		break;
	case PW_REG_CKSYS_INFRA_RMB:
		val = pwrctrl->reg_cksys_infra_rmb;
		break;
	case PW_REG_CKSYS_PMIC_RMB:
		val = pwrctrl->reg_cksys_pmic_rmb;
		break;
	case PW_REG_CKSYS_SRCCLKENA_MB:
		val = pwrctrl->reg_cksys_srcclkena_mb;
		break;
	case PW_REG_CKSYS_VCORE_RMB:
		val = pwrctrl->reg_cksys_vcore_rmb;
		break;
	case PW_REG_CKSYS_VRF18_RMB:
		val = pwrctrl->reg_cksys_vrf18_rmb;
		break;
	case PW_REG_CKSYS_1_APSRC_RMB:
		val = pwrctrl->reg_cksys_1_apsrc_rmb;
		break;
	case PW_REG_CKSYS_1_DDREN_RMB:
		val = pwrctrl->reg_cksys_1_ddren_rmb;
		break;
	case PW_REG_CKSYS_1_EMI_RMB:
		val = pwrctrl->reg_cksys_1_emi_rmb;
		break;
	case PW_REG_CKSYS_1_INFRA_RMB:
		val = pwrctrl->reg_cksys_1_infra_rmb;
		break;
	case PW_REG_CKSYS_1_PMIC_RMB:
		val = pwrctrl->reg_cksys_1_pmic_rmb;
		break;
	case PW_REG_CKSYS_1_SRCCLKENA_MB:
		val = pwrctrl->reg_cksys_1_srcclkena_mb;
		break;
	case PW_REG_CKSYS_1_VCORE_RMB:
		val = pwrctrl->reg_cksys_1_vcore_rmb;
		break;
	case PW_REG_CKSYS_1_VRF18_RMB:
		val = pwrctrl->reg_cksys_1_vrf18_rmb;
		break;

	/* SPM_SRC_MASK_6 */
	case PW_REG_CKSYS_2_APSRC_RMB:
		val = pwrctrl->reg_cksys_2_apsrc_rmb;
		break;
	case PW_REG_CKSYS_2_DDREN_RMB:
		val = pwrctrl->reg_cksys_2_ddren_rmb;
		break;
	case PW_REG_CKSYS_2_EMI_RMB:
		val = pwrctrl->reg_cksys_2_emi_rmb;
		break;
	case PW_REG_CKSYS_2_INFRA_RMB:
		val = pwrctrl->reg_cksys_2_infra_rmb;
		break;
	case PW_REG_CKSYS_2_PMIC_RMB:
		val = pwrctrl->reg_cksys_2_pmic_rmb;
		break;
	case PW_REG_CKSYS_2_SRCCLKENA_MB:
		val = pwrctrl->reg_cksys_2_srcclkena_mb;
		break;
	case PW_REG_CKSYS_2_VCORE_RMB:
		val = pwrctrl->reg_cksys_2_vcore_rmb;
		break;
	case PW_REG_CKSYS_2_VRF18_RMB:
		val = pwrctrl->reg_cksys_2_vrf18_rmb;
		break;
	case PW_REG_CONN_APSRC_RMB:
		val = pwrctrl->reg_conn_apsrc_rmb;
		break;
	case PW_REG_CONN_DDREN_RMB:
		val = pwrctrl->reg_conn_ddren_rmb;
		break;
	case PW_REG_CONN_EMI_RMB:
		val = pwrctrl->reg_conn_emi_rmb;
		break;
	case PW_REG_CONN_INFRA_RMB:
		val = pwrctrl->reg_conn_infra_rmb;
		break;
	case PW_REG_CONN_PMIC_RMB:
		val = pwrctrl->reg_conn_pmic_rmb;
		break;
	case PW_REG_CONN_SRCCLKENA_MB:
		val = pwrctrl->reg_conn_srcclkena_mb;
		break;
	case PW_REG_CONN_SRCCLKENB_MB:
		val = pwrctrl->reg_conn_srcclkenb_mb;
		break;
	case PW_REG_CONN_VCORE_RMB:
		val = pwrctrl->reg_conn_vcore_rmb;
		break;
	case PW_REG_CONN_VRF18_RMB:
		val = pwrctrl->reg_conn_vrf18_rmb;
		break;
	case PW_REG_CORECFG_APSRC_RMB:
		val = pwrctrl->reg_corecfg_apsrc_rmb;
		break;
	case PW_REG_CORECFG_DDREN_RMB:
		val = pwrctrl->reg_corecfg_ddren_rmb;
		break;
	case PW_REG_CORECFG_EMI_RMB:
		val = pwrctrl->reg_corecfg_emi_rmb;
		break;
	case PW_REG_CORECFG_INFRA_RMB:
		val = pwrctrl->reg_corecfg_infra_rmb;
		break;
	case PW_REG_CORECFG_PMIC_RMB:
		val = pwrctrl->reg_corecfg_pmic_rmb;
		break;
	case PW_REG_CORECFG_SRCCLKENA_MB:
		val = pwrctrl->reg_corecfg_srcclkena_mb;
		break;
	case PW_REG_CORECFG_VCORE_RMB:
		val = pwrctrl->reg_corecfg_vcore_rmb;
		break;
	case PW_REG_CORECFG_VRF18_RMB:
		val = pwrctrl->reg_corecfg_vrf18_rmb;
		break;

	/* SPM_SRC_MASK_7 */
	case PW_REG_CPUEB_APSRC_RMB:
		val = pwrctrl->reg_cpueb_apsrc_rmb;
		break;
	case PW_REG_CPUEB_DDREN_RMB:
		val = pwrctrl->reg_cpueb_ddren_rmb;
		break;
	case PW_REG_CPUEB_EMI_RMB:
		val = pwrctrl->reg_cpueb_emi_rmb;
		break;
	case PW_REG_CPUEB_INFRA_RMB:
		val = pwrctrl->reg_cpueb_infra_rmb;
		break;
	case PW_REG_CPUEB_PMIC_RMB:
		val = pwrctrl->reg_cpueb_pmic_rmb;
		break;
	case PW_REG_CPUEB_SRCCLKENA_MB:
		val = pwrctrl->reg_cpueb_srcclkena_mb;
		break;
	case PW_REG_CPUEB_VCORE_RMB:
		val = pwrctrl->reg_cpueb_vcore_rmb;
		break;
	case PW_REG_CPUEB_VRF18_RMB:
		val = pwrctrl->reg_cpueb_vrf18_rmb;
		break;
	case PW_REG_DISP0_APSRC_RMB:
		val = pwrctrl->reg_disp0_apsrc_rmb;
		break;
	case PW_REG_DISP0_DDREN_RMB:
		val = pwrctrl->reg_disp0_ddren_rmb;
		break;
	case PW_REG_DISP0_EMI_RMB:
		val = pwrctrl->reg_disp0_emi_rmb;
		break;
	case PW_REG_DISP0_INFRA_RMB:
		val = pwrctrl->reg_disp0_infra_rmb;
		break;
	case PW_REG_DISP0_PMIC_RMB:
		val = pwrctrl->reg_disp0_pmic_rmb;
		break;
	case PW_REG_DISP0_SRCCLKENA_MB:
		val = pwrctrl->reg_disp0_srcclkena_mb;
		break;
	case PW_REG_DISP0_VRF18_RMB:
		val = pwrctrl->reg_disp0_vrf18_rmb;
		break;
	case PW_REG_DISP1_APSRC_RMB:
		val = pwrctrl->reg_disp1_apsrc_rmb;
		break;
	case PW_REG_DISP1_DDREN_RMB:
		val = pwrctrl->reg_disp1_ddren_rmb;
		break;
	case PW_REG_DISP1_EMI_RMB:
		val = pwrctrl->reg_disp1_emi_rmb;
		break;
	case PW_REG_DISP1_INFRA_RMB:
		val = pwrctrl->reg_disp1_infra_rmb;
		break;
	case PW_REG_DISP1_PMIC_RMB:
		val = pwrctrl->reg_disp1_pmic_rmb;
		break;
	case PW_REG_DISP1_SRCCLKENA_MB:
		val = pwrctrl->reg_disp1_srcclkena_mb;
		break;
	case PW_REG_DISP1_VRF18_RMB:
		val = pwrctrl->reg_disp1_vrf18_rmb;
		break;
	case PW_REG_DPM_APSRC_RMB:
		val = pwrctrl->reg_dpm_apsrc_rmb;
		break;
	case PW_REG_DPM_DDREN_RMB:
		val = pwrctrl->reg_dpm_ddren_rmb;
		break;

	/* SPM_SRC_MASK_8 */
	case PW_REG_DPM_EMI_RMB:
		val = pwrctrl->reg_dpm_emi_rmb;
		break;
	case PW_REG_DPM_INFRA_RMB:
		val = pwrctrl->reg_dpm_infra_rmb;
		break;
	case PW_REG_DPM_PMIC_RMB:
		val = pwrctrl->reg_dpm_pmic_rmb;
		break;
	case PW_REG_DPM_SRCCLKENA_MB:
		val = pwrctrl->reg_dpm_srcclkena_mb;
		break;
	case PW_REG_DPM_VCORE_RMB:
		val = pwrctrl->reg_dpm_vcore_rmb;
		break;
	case PW_REG_DPM_VRF18_RMB:
		val = pwrctrl->reg_dpm_vrf18_rmb;
		break;
	case PW_REG_DPMAIF_APSRC_RMB:
		val = pwrctrl->reg_dpmaif_apsrc_rmb;
		break;
	case PW_REG_DPMAIF_DDREN_RMB:
		val = pwrctrl->reg_dpmaif_ddren_rmb;
		break;
	case PW_REG_DPMAIF_EMI_RMB:
		val = pwrctrl->reg_dpmaif_emi_rmb;
		break;
	case PW_REG_DPMAIF_INFRA_RMB:
		val = pwrctrl->reg_dpmaif_infra_rmb;
		break;
	case PW_REG_DPMAIF_PMIC_RMB:
		val = pwrctrl->reg_dpmaif_pmic_rmb;
		break;
	case PW_REG_DPMAIF_SRCCLKENA_MB:
		val = pwrctrl->reg_dpmaif_srcclkena_mb;
		break;
	case PW_REG_DPMAIF_VCORE_RMB:
		val = pwrctrl->reg_dpmaif_vcore_rmb;
		break;
	case PW_REG_DPMAIF_VRF18_RMB:
		val = pwrctrl->reg_dpmaif_vrf18_rmb;
		break;

	/* SPM_SRC_MASK_9 */
	case PW_REG_DVFSRC_LEVEL_RMB:
		val = pwrctrl->reg_dvfsrc_level_rmb;
		break;
	case PW_REG_EMISYS_APSRC_RMB:
		val = pwrctrl->reg_emisys_apsrc_rmb;
		break;
	case PW_REG_EMISYS_DDREN_RMB:
		val = pwrctrl->reg_emisys_ddren_rmb;
		break;
	case PW_REG_EMISYS_EMI_RMB:
		val = pwrctrl->reg_emisys_emi_rmb;
		break;
	case PW_REG_EMISYS_INFRA_RMB:
		val = pwrctrl->reg_emisys_infra_rmb;
		break;
	case PW_REG_EMISYS_PMIC_RMB:
		val = pwrctrl->reg_emisys_pmic_rmb;
		break;
	case PW_REG_EMISYS_SRCCLKENA_MB:
		val = pwrctrl->reg_emisys_srcclkena_mb;
		break;
	case PW_REG_EMISYS_VCORE_RMB:
		val = pwrctrl->reg_emisys_vcore_rmb;
		break;
	case PW_REG_EMISYS_VRF18_RMB:
		val = pwrctrl->reg_emisys_vrf18_rmb;
		break;
	case PW_REG_GCE_APSRC_RMB:
		val = pwrctrl->reg_gce_apsrc_rmb;
		break;
	case PW_REG_GCE_DDREN_RMB:
		val = pwrctrl->reg_gce_ddren_rmb;
		break;
	case PW_REG_GCE_EMI_RMB:
		val = pwrctrl->reg_gce_emi_rmb;
		break;
	case PW_REG_GCE_INFRA_RMB:
		val = pwrctrl->reg_gce_infra_rmb;
		break;
	case PW_REG_GCE_PMIC_RMB:
		val = pwrctrl->reg_gce_pmic_rmb;
		break;
	case PW_REG_GCE_SRCCLKENA_MB:
		val = pwrctrl->reg_gce_srcclkena_mb;
		break;
	case PW_REG_GCE_VCORE_RMB:
		val = pwrctrl->reg_gce_vcore_rmb;
		break;
	case PW_REG_GCE_VRF18_RMB:
		val = pwrctrl->reg_gce_vrf18_rmb;
		break;
	case PW_REG_GPUEB_APSRC_RMB:
		val = pwrctrl->reg_gpueb_apsrc_rmb;
		break;
	case PW_REG_GPUEB_DDREN_RMB:
		val = pwrctrl->reg_gpueb_ddren_rmb;
		break;
	case PW_REG_GPUEB_EMI_RMB:
		val = pwrctrl->reg_gpueb_emi_rmb;
		break;
	case PW_REG_GPUEB_INFRA_RMB:
		val = pwrctrl->reg_gpueb_infra_rmb;
		break;
	case PW_REG_GPUEB_PMIC_RMB:
		val = pwrctrl->reg_gpueb_pmic_rmb;
		break;
	case PW_REG_GPUEB_SRCCLKENA_MB:
		val = pwrctrl->reg_gpueb_srcclkena_mb;
		break;
	case PW_REG_GPUEB_VCORE_RMB:
		val = pwrctrl->reg_gpueb_vcore_rmb;
		break;
	case PW_REG_GPUEB_VRF18_RMB:
		val = pwrctrl->reg_gpueb_vrf18_rmb;
		break;
	case PW_REG_HWCCF_APSRC_RMB:
		val = pwrctrl->reg_hwccf_apsrc_rmb;
		break;
	case PW_REG_HWCCF_DDREN_RMB:
		val = pwrctrl->reg_hwccf_ddren_rmb;
		break;
	case PW_REG_HWCCF_EMI_RMB:
		val = pwrctrl->reg_hwccf_emi_rmb;
		break;
	case PW_REG_HWCCF_INFRA_RMB:
		val = pwrctrl->reg_hwccf_infra_rmb;
		break;
	case PW_REG_HWCCF_PMIC_RMB:
		val = pwrctrl->reg_hwccf_pmic_rmb;
		break;
	case PW_REG_HWCCF_SRCCLKENA_MB:
		val = pwrctrl->reg_hwccf_srcclkena_mb;
		break;
	case PW_REG_HWCCF_VCORE_RMB:
		val = pwrctrl->reg_hwccf_vcore_rmb;
		break;

	/* SPM_SRC_MASK_10 */
	case PW_REG_HWCCF_VRF18_RMB:
		val = pwrctrl->reg_hwccf_vrf18_rmb;
		break;
	case PW_REG_IMG_APSRC_RMB:
		val = pwrctrl->reg_img_apsrc_rmb;
		break;
	case PW_REG_IMG_DDREN_RMB:
		val = pwrctrl->reg_img_ddren_rmb;
		break;
	case PW_REG_IMG_EMI_RMB:
		val = pwrctrl->reg_img_emi_rmb;
		break;
	case PW_REG_IMG_INFRA_RMB:
		val = pwrctrl->reg_img_infra_rmb;
		break;
	case PW_REG_IMG_PMIC_RMB:
		val = pwrctrl->reg_img_pmic_rmb;
		break;
	case PW_REG_IMG_SRCCLKENA_MB:
		val = pwrctrl->reg_img_srcclkena_mb;
		break;
	case PW_REG_IMG_VRF18_RMB:
		val = pwrctrl->reg_img_vrf18_rmb;
		break;
	case PW_REG_INFRASYS_APSRC_RMB:
		val = pwrctrl->reg_infrasys_apsrc_rmb;
		break;
	case PW_REG_INFRASYS_DDREN_RMB:
		val = pwrctrl->reg_infrasys_ddren_rmb;
		break;
	case PW_REG_INFRASYS_EMI_RMB:
		val = pwrctrl->reg_infrasys_emi_rmb;
		break;
	case PW_REG_INFRASYS_INFRA_RMB:
		val = pwrctrl->reg_infrasys_infra_rmb;
		break;
	case PW_REG_INFRASYS_PMIC_RMB:
		val = pwrctrl->reg_infrasys_pmic_rmb;
		break;
	case PW_REG_INFRASYS_SRCCLKENA_MB:
		val = pwrctrl->reg_infrasys_srcclkena_mb;
		break;
	case PW_REG_INFRASYS_VCORE_RMB:
		val = pwrctrl->reg_infrasys_vcore_rmb;
		break;
	case PW_REG_INFRASYS_VRF18_RMB:
		val = pwrctrl->reg_infrasys_vrf18_rmb;
		break;
	case PW_REG_IPIC_INFRA_RMB:
		val = pwrctrl->reg_ipic_infra_rmb;
		break;
	case PW_REG_IPIC_VRF18_RMB:
		val = pwrctrl->reg_ipic_vrf18_rmb;
		break;
	case PW_REG_MCU_APSRC_RMB:
		val = pwrctrl->reg_mcu_apsrc_rmb;
		break;
	case PW_REG_MCU_DDREN_RMB:
		val = pwrctrl->reg_mcu_ddren_rmb;
		break;
	case PW_REG_MCU_EMI_RMB:
		val = pwrctrl->reg_mcu_emi_rmb;
		break;
	case PW_REG_MCU_INFRA_RMB:
		val = pwrctrl->reg_mcu_infra_rmb;
		break;
	case PW_REG_MCU_PMIC_RMB:
		val = pwrctrl->reg_mcu_pmic_rmb;
		break;
	case PW_REG_MCU_SRCCLKENA_MB:
		val = pwrctrl->reg_mcu_srcclkena_mb;
		break;
	case PW_REG_MCU_VCORE_RMB:
		val = pwrctrl->reg_mcu_vcore_rmb;
		break;
	case PW_REG_MCU_VRF18_RMB:
		val = pwrctrl->reg_mcu_vrf18_rmb;
		break;
	case PW_REG_MD_APSRC_RMB:
		val = pwrctrl->reg_md_apsrc_rmb;
		break;
	case PW_REG_MD_DDREN_RMB:
		val = pwrctrl->reg_md_ddren_rmb;
		break;
	case PW_REG_MD_EMI_RMB:
		val = pwrctrl->reg_md_emi_rmb;
		break;
	case PW_REG_MD_INFRA_RMB:
		val = pwrctrl->reg_md_infra_rmb;
		break;
	case PW_REG_MD_PMIC_RMB:
		val = pwrctrl->reg_md_pmic_rmb;
		break;
	case PW_REG_MD_SRCCLKENA_MB:
		val = pwrctrl->reg_md_srcclkena_mb;
		break;

	/* SPM_SRC_MASK_11 */
	case PW_REG_MD_SRCCLKENA1_MB:
		val = pwrctrl->reg_md_srcclkena1_mb;
		break;
	case PW_REG_MD_VCORE_RMB:
		val = pwrctrl->reg_md_vcore_rmb;
		break;
	case PW_REG_MD_VRF18_RMB:
		val = pwrctrl->reg_md_vrf18_rmb;
		break;
	case PW_REG_MM_PROC_APSRC_RMB:
		val = pwrctrl->reg_mm_proc_apsrc_rmb;
		break;
	case PW_REG_MM_PROC_DDREN_RMB:
		val = pwrctrl->reg_mm_proc_ddren_rmb;
		break;
	case PW_REG_MM_PROC_EMI_RMB:
		val = pwrctrl->reg_mm_proc_emi_rmb;
		break;
	case PW_REG_MM_PROC_INFRA_RMB:
		val = pwrctrl->reg_mm_proc_infra_rmb;
		break;
	case PW_REG_MM_PROC_PMIC_RMB:
		val = pwrctrl->reg_mm_proc_pmic_rmb;
		break;
	case PW_REG_MM_PROC_SRCCLKENA_MB:
		val = pwrctrl->reg_mm_proc_srcclkena_mb;
		break;
	case PW_REG_MM_PROC_VCORE_RMB:
		val = pwrctrl->reg_mm_proc_vcore_rmb;
		break;
	case PW_REG_MM_PROC_VRF18_RMB:
		val = pwrctrl->reg_mm_proc_vrf18_rmb;
		break;
	case PW_REG_MML0_APSRC_RMB:
		val = pwrctrl->reg_mml0_apsrc_rmb;
		break;
	case PW_REG_MML0_DDREN_RMB:
		val = pwrctrl->reg_mml0_ddren_rmb;
		break;
	case PW_REG_MML0_EMI_RMB:
		val = pwrctrl->reg_mml0_emi_rmb;
		break;
	case PW_REG_MML0_INFRA_RMB:
		val = pwrctrl->reg_mml0_infra_rmb;
		break;
	case PW_REG_MML0_PMIC_RMB:
		val = pwrctrl->reg_mml0_pmic_rmb;
		break;
	case PW_REG_MML0_SRCCLKENA_MB:
		val = pwrctrl->reg_mml0_srcclkena_mb;
		break;
	case PW_REG_MML0_VRF18_RMB:
		val = pwrctrl->reg_mml0_vrf18_rmb;
		break;
	case PW_REG_MML1_APSRC_RMB:
		val = pwrctrl->reg_mml1_apsrc_rmb;
		break;
	case PW_REG_MML1_DDREN_RMB:
		val = pwrctrl->reg_mml1_ddren_rmb;
		break;
	case PW_REG_MML1_EMI_RMB:
		val = pwrctrl->reg_mml1_emi_rmb;
		break;
	case PW_REG_MML1_INFRA_RMB:
		val = pwrctrl->reg_mml1_infra_rmb;
		break;
	case PW_REG_MML1_PMIC_RMB:
		val = pwrctrl->reg_mml1_pmic_rmb;
		break;
	case PW_REG_MML1_SRCCLKENA_MB:
		val = pwrctrl->reg_mml1_srcclkena_mb;
		break;
	case PW_REG_MML1_VRF18_RMB:
		val = pwrctrl->reg_mml1_vrf18_rmb;
		break;
	case PW_REG_OVL0_APSRC_RMB:
		val = pwrctrl->reg_ovl0_apsrc_rmb;
		break;
	case PW_REG_OVL0_DDREN_RMB:
		val = pwrctrl->reg_ovl0_ddren_rmb;
		break;
	case PW_REG_OVL0_EMI_RMB:
		val = pwrctrl->reg_ovl0_emi_rmb;
		break;
	case PW_REG_OVL0_INFRA_RMB:
		val = pwrctrl->reg_ovl0_infra_rmb;
		break;
	case PW_REG_OVL0_PMIC_RMB:
		val = pwrctrl->reg_ovl0_pmic_rmb;
		break;
	case PW_REG_OVL0_SRCCLKENA_MB:
		val = pwrctrl->reg_ovl0_srcclkena_mb;
		break;
	case PW_REG_OVL0_VRF18_RMB:
		val = pwrctrl->reg_ovl0_vrf18_rmb;
		break;

	/* SPM_SRC_MASK_12 */
	case PW_REG_OVL1_APSRC_RMB:
		val = pwrctrl->reg_ovl1_apsrc_rmb;
		break;
	case PW_REG_OVL1_DDREN_RMB:
		val = pwrctrl->reg_ovl1_ddren_rmb;
		break;
	case PW_REG_OVL1_EMI_RMB:
		val = pwrctrl->reg_ovl1_emi_rmb;
		break;
	case PW_REG_OVL1_INFRA_RMB:
		val = pwrctrl->reg_ovl1_infra_rmb;
		break;
	case PW_REG_OVL1_PMIC_RMB:
		val = pwrctrl->reg_ovl1_pmic_rmb;
		break;
	case PW_REG_OVL1_SRCCLKENA_MB:
		val = pwrctrl->reg_ovl1_srcclkena_mb;
		break;
	case PW_REG_OVL1_VRF18_RMB:
		val = pwrctrl->reg_ovl1_vrf18_rmb;
		break;
	case PW_REG_PCIE0_APSRC_RMB:
		val = pwrctrl->reg_pcie0_apsrc_rmb;
		break;
	case PW_REG_PCIE0_DDREN_RMB:
		val = pwrctrl->reg_pcie0_ddren_rmb;
		break;
	case PW_REG_PCIE0_EMI_RMB:
		val = pwrctrl->reg_pcie0_emi_rmb;
		break;
	case PW_REG_PCIE0_INFRA_RMB:
		val = pwrctrl->reg_pcie0_infra_rmb;
		break;
	case PW_REG_PCIE0_PMIC_RMB:
		val = pwrctrl->reg_pcie0_pmic_rmb;
		break;
	case PW_REG_PCIE0_SRCCLKENA_MB:
		val = pwrctrl->reg_pcie0_srcclkena_mb;
		break;
	case PW_REG_PCIE0_VCORE_RMB:
		val = pwrctrl->reg_pcie0_vcore_rmb;
		break;
	case PW_REG_PCIE0_VRF18_RMB:
		val = pwrctrl->reg_pcie0_vrf18_rmb;
		break;
	case PW_REG_PCIE1_APSRC_RMB:
		val = pwrctrl->reg_pcie1_apsrc_rmb;
		break;
	case PW_REG_PCIE1_DDREN_RMB:
		val = pwrctrl->reg_pcie1_ddren_rmb;
		break;
	case PW_REG_PCIE1_EMI_RMB:
		val = pwrctrl->reg_pcie1_emi_rmb;
		break;
	case PW_REG_PCIE1_INFRA_RMB:
		val = pwrctrl->reg_pcie1_infra_rmb;
		break;
	case PW_REG_PCIE1_PMIC_RMB:
		val = pwrctrl->reg_pcie1_pmic_rmb;
		break;
	case PW_REG_PCIE1_SRCCLKENA_MB:
		val = pwrctrl->reg_pcie1_srcclkena_mb;
		break;
	case PW_REG_PCIE1_VCORE_RMB:
		val = pwrctrl->reg_pcie1_vcore_rmb;
		break;
	case PW_REG_PCIE1_VRF18_RMB:
		val = pwrctrl->reg_pcie1_vrf18_rmb;
		break;
	case PW_REG_PERISYS_APSRC_RMB:
		val = pwrctrl->reg_perisys_apsrc_rmb;
		break;
	case PW_REG_PERISYS_DDREN_RMB:
		val = pwrctrl->reg_perisys_ddren_rmb;
		break;
	case PW_REG_PERISYS_EMI_RMB:
		val = pwrctrl->reg_perisys_emi_rmb;
		break;
	case PW_REG_PERISYS_INFRA_RMB:
		val = pwrctrl->reg_perisys_infra_rmb;
		break;
	case PW_REG_PERISYS_PMIC_RMB:
		val = pwrctrl->reg_perisys_pmic_rmb;
		break;
	case PW_REG_PERISYS_SRCCLKENA_MB:
		val = pwrctrl->reg_perisys_srcclkena_mb;
		break;
	case PW_REG_PERISYS_VCORE_RMB:
		val = pwrctrl->reg_perisys_vcore_rmb;
		break;
	case PW_REG_PERISYS_VRF18_RMB:
		val = pwrctrl->reg_perisys_vrf18_rmb;
		break;
	case PW_REG_PMSR_APSRC_RMB:
		val = pwrctrl->reg_pmsr_apsrc_rmb;
		break;

	/* SPM_SRC_MASK_13 */
	case PW_REG_PMSR_DDREN_RMB:
		val = pwrctrl->reg_pmsr_ddren_rmb;
		break;
	case PW_REG_PMSR_EMI_RMB:
		val = pwrctrl->reg_pmsr_emi_rmb;
		break;
	case PW_REG_PMSR_INFRA_RMB:
		val = pwrctrl->reg_pmsr_infra_rmb;
		break;
	case PW_REG_PMSR_PMIC_RMB:
		val = pwrctrl->reg_pmsr_pmic_rmb;
		break;
	case PW_REG_PMSR_SRCCLKENA_MB:
		val = pwrctrl->reg_pmsr_srcclkena_mb;
		break;
	case PW_REG_PMSR_VCORE_RMB:
		val = pwrctrl->reg_pmsr_vcore_rmb;
		break;
	case PW_REG_PMSR_VRF18_RMB:
		val = pwrctrl->reg_pmsr_vrf18_rmb;
		break;
	case PW_REG_SCP_APSRC_RMB:
		val = pwrctrl->reg_scp_apsrc_rmb;
		break;
	case PW_REG_SCP_DDREN_RMB:
		val = pwrctrl->reg_scp_ddren_rmb;
		break;
	case PW_REG_SCP_EMI_RMB:
		val = pwrctrl->reg_scp_emi_rmb;
		break;
	case PW_REG_SCP_INFRA_RMB:
		val = pwrctrl->reg_scp_infra_rmb;
		break;
	case PW_REG_SCP_PMIC_RMB:
		val = pwrctrl->reg_scp_pmic_rmb;
		break;
	case PW_REG_SCP_SRCCLKENA_MB:
		val = pwrctrl->reg_scp_srcclkena_mb;
		break;
	case PW_REG_SCP_VCORE_RMB:
		val = pwrctrl->reg_scp_vcore_rmb;
		break;
	case PW_REG_SCP_VRF18_RMB:
		val = pwrctrl->reg_scp_vrf18_rmb;
		break;
	case PW_REG_SPU_HWR_APSRC_RMB:
		val = pwrctrl->reg_spu_hwr_apsrc_rmb;
		break;
	case PW_REG_SPU_HWR_DDREN_RMB:
		val = pwrctrl->reg_spu_hwr_ddren_rmb;
		break;
	case PW_REG_SPU_HWR_EMI_RMB:
		val = pwrctrl->reg_spu_hwr_emi_rmb;
		break;
	case PW_REG_SPU_HWR_INFRA_RMB:
		val = pwrctrl->reg_spu_hwr_infra_rmb;
		break;
	case PW_REG_SPU_HWR_PMIC_RMB:
		val = pwrctrl->reg_spu_hwr_pmic_rmb;
		break;
	case PW_REG_SPU_HWR_SRCCLKENA_MB:
		val = pwrctrl->reg_spu_hwr_srcclkena_mb;
		break;
	case PW_REG_SPU_HWR_VCORE_RMB:
		val = pwrctrl->reg_spu_hwr_vcore_rmb;
		break;
	case PW_REG_SPU_HWR_VRF18_RMB:
		val = pwrctrl->reg_spu_hwr_vrf18_rmb;
		break;
	case PW_REG_SPU_ISE_APSRC_RMB:
		val = pwrctrl->reg_spu_ise_apsrc_rmb;
		break;
	case PW_REG_SPU_ISE_DDREN_RMB:
		val = pwrctrl->reg_spu_ise_ddren_rmb;
		break;
	case PW_REG_SPU_ISE_EMI_RMB:
		val = pwrctrl->reg_spu_ise_emi_rmb;
		break;
	case PW_REG_SPU_ISE_INFRA_RMB:
		val = pwrctrl->reg_spu_ise_infra_rmb;
		break;
	case PW_REG_SPU_ISE_PMIC_RMB:
		val = pwrctrl->reg_spu_ise_pmic_rmb;
		break;
	case PW_REG_SPU_ISE_SRCCLKENA_MB:
		val = pwrctrl->reg_spu_ise_srcclkena_mb;
		break;
	case PW_REG_SPU_ISE_VCORE_RMB:
		val = pwrctrl->reg_spu_ise_vcore_rmb;
		break;
	case PW_REG_SPU_ISE_VRF18_RMB:
		val = pwrctrl->reg_spu_ise_vrf18_rmb;
		break;

	/* SPM_SRC_MASK_14 */
	case PW_REG_SRCCLKENI_INFRA_RMB:
		val = pwrctrl->reg_srcclkeni_infra_rmb;
		break;
	case PW_REG_SRCCLKENI_PMIC_RMB:
		val = pwrctrl->reg_srcclkeni_pmic_rmb;
		break;
	case PW_REG_SRCCLKENI_SRCCLKENA_MB:
		val = pwrctrl->reg_srcclkeni_srcclkena_mb;
		break;
	case PW_REG_SRCCLKENI_VCORE_RMB:
		val = pwrctrl->reg_srcclkeni_vcore_rmb;
		break;
	case PW_REG_SSPM_APSRC_RMB:
		val = pwrctrl->reg_sspm_apsrc_rmb;
		break;
	case PW_REG_SSPM_DDREN_RMB:
		val = pwrctrl->reg_sspm_ddren_rmb;
		break;
	case PW_REG_SSPM_EMI_RMB:
		val = pwrctrl->reg_sspm_emi_rmb;
		break;
	case PW_REG_SSPM_INFRA_RMB:
		val = pwrctrl->reg_sspm_infra_rmb;
		break;
	case PW_REG_SSPM_PMIC_RMB:
		val = pwrctrl->reg_sspm_pmic_rmb;
		break;
	case PW_REG_SSPM_SRCCLKENA_MB:
		val = pwrctrl->reg_sspm_srcclkena_mb;
		break;
	case PW_REG_SSPM_VRF18_RMB:
		val = pwrctrl->reg_sspm_vrf18_rmb;
		break;
	case PW_REG_SSRSYS_APSRC_RMB:
		val = pwrctrl->reg_ssrsys_apsrc_rmb;
		break;
	case PW_REG_SSRSYS_DDREN_RMB:
		val = pwrctrl->reg_ssrsys_ddren_rmb;
		break;
	case PW_REG_SSRSYS_EMI_RMB:
		val = pwrctrl->reg_ssrsys_emi_rmb;
		break;
	case PW_REG_SSRSYS_INFRA_RMB:
		val = pwrctrl->reg_ssrsys_infra_rmb;
		break;
	case PW_REG_SSRSYS_PMIC_RMB:
		val = pwrctrl->reg_ssrsys_pmic_rmb;
		break;
	case PW_REG_SSRSYS_SRCCLKENA_MB:
		val = pwrctrl->reg_ssrsys_srcclkena_mb;
		break;
	case PW_REG_SSRSYS_VCORE_RMB:
		val = pwrctrl->reg_ssrsys_vcore_rmb;
		break;
	case PW_REG_SSRSYS_VRF18_RMB:
		val = pwrctrl->reg_ssrsys_vrf18_rmb;
		break;
	case PW_REG_SSUSB_APSRC_RMB:
		val = pwrctrl->reg_ssusb_apsrc_rmb;
		break;
	case PW_REG_SSUSB_DDREN_RMB:
		val = pwrctrl->reg_ssusb_ddren_rmb;
		break;
	case PW_REG_SSUSB_EMI_RMB:
		val = pwrctrl->reg_ssusb_emi_rmb;
		break;
	case PW_REG_SSUSB_INFRA_RMB:
		val = pwrctrl->reg_ssusb_infra_rmb;
		break;
	case PW_REG_SSUSB_PMIC_RMB:
		val = pwrctrl->reg_ssusb_pmic_rmb;
		break;
	case PW_REG_SSUSB_SRCCLKENA_MB:
		val = pwrctrl->reg_ssusb_srcclkena_mb;
		break;
	case PW_REG_SSUSB_VCORE_RMB:
		val = pwrctrl->reg_ssusb_vcore_rmb;
		break;
	case PW_REG_SSUSB_VRF18_RMB:
		val = pwrctrl->reg_ssusb_vrf18_rmb;
		break;
	case PW_REG_UART_HUB_INFRA_RMB:
		val = pwrctrl->reg_uart_hub_infra_rmb;
		break;

	/* SPM_SRC_MASK_15 */
	case PW_REG_UART_HUB_PMIC_RMB:
		val = pwrctrl->reg_uart_hub_pmic_rmb;
		break;
	case PW_REG_UART_HUB_SRCCLKENA_MB:
		val = pwrctrl->reg_uart_hub_srcclkena_mb;
		break;
	case PW_REG_UART_HUB_VCORE_RMB:
		val = pwrctrl->reg_uart_hub_vcore_rmb;
		break;
	case PW_REG_UART_HUB_VRF18_RMB:
		val = pwrctrl->reg_uart_hub_vrf18_rmb;
		break;
	case PW_REG_UFS_APSRC_RMB:
		val = pwrctrl->reg_ufs_apsrc_rmb;
		break;
	case PW_REG_UFS_DDREN_RMB:
		val = pwrctrl->reg_ufs_ddren_rmb;
		break;
	case PW_REG_UFS_EMI_RMB:
		val = pwrctrl->reg_ufs_emi_rmb;
		break;
	case PW_REG_UFS_INFRA_RMB:
		val = pwrctrl->reg_ufs_infra_rmb;
		break;
	case PW_REG_UFS_PMIC_RMB:
		val = pwrctrl->reg_ufs_pmic_rmb;
		break;
	case PW_REG_UFS_SRCCLKENA_MB:
		val = pwrctrl->reg_ufs_srcclkena_mb;
		break;
	case PW_REG_UFS_VCORE_RMB:
		val = pwrctrl->reg_ufs_vcore_rmb;
		break;
	case PW_REG_UFS_VRF18_RMB:
		val = pwrctrl->reg_ufs_vrf18_rmb;
		break;
	case PW_REG_VDEC_APSRC_RMB:
		val = pwrctrl->reg_vdec_apsrc_rmb;
		break;
	case PW_REG_VDEC_DDREN_RMB:
		val = pwrctrl->reg_vdec_ddren_rmb;
		break;
	case PW_REG_VDEC_EMI_RMB:
		val = pwrctrl->reg_vdec_emi_rmb;
		break;
	case PW_REG_VDEC_INFRA_RMB:
		val = pwrctrl->reg_vdec_infra_rmb;
		break;
	case PW_REG_VDEC_PMIC_RMB:
		val = pwrctrl->reg_vdec_pmic_rmb;
		break;
	case PW_REG_VDEC_SRCCLKENA_MB:
		val = pwrctrl->reg_vdec_srcclkena_mb;
		break;
	case PW_REG_VDEC_VRF18_RMB:
		val = pwrctrl->reg_vdec_vrf18_rmb;
		break;
	case PW_REG_VENC_APSRC_RMB:
		val = pwrctrl->reg_venc_apsrc_rmb;
		break;
	case PW_REG_VENC_DDREN_RMB:
		val = pwrctrl->reg_venc_ddren_rmb;
		break;
	case PW_REG_VENC_EMI_RMB:
		val = pwrctrl->reg_venc_emi_rmb;
		break;
	case PW_REG_VENC_INFRA_RMB:
		val = pwrctrl->reg_venc_infra_rmb;
		break;
	case PW_REG_VENC_PMIC_RMB:
		val = pwrctrl->reg_venc_pmic_rmb;
		break;
	case PW_REG_VENC_SRCCLKENA_MB:
		val = pwrctrl->reg_venc_srcclkena_mb;
		break;
	case PW_REG_VENC_VRF18_RMB:
		val = pwrctrl->reg_venc_vrf18_rmb;
		break;
	case PW_REG_VLPCFG_APSRC_RMB:
		val = pwrctrl->reg_vlpcfg_apsrc_rmb;
		break;
	case PW_REG_VLPCFG_DDREN_RMB:
		val = pwrctrl->reg_vlpcfg_ddren_rmb;
		break;
	case PW_REG_VLPCFG_EMI_RMB:
		val = pwrctrl->reg_vlpcfg_emi_rmb;
		break;
	case PW_REG_VLPCFG_INFRA_RMB:
		val = pwrctrl->reg_vlpcfg_infra_rmb;
		break;
	case PW_REG_VLPCFG_PMIC_RMB:
		val = pwrctrl->reg_vlpcfg_pmic_rmb;
		break;
	case PW_REG_VLPCFG_SRCCLKENA_MB:
		val = pwrctrl->reg_vlpcfg_srcclkena_mb;
		break;

	/* SPM_SRC_MASK_16 */
	case PW_REG_VLPCFG_VCORE_RMB:
		val = pwrctrl->reg_vlpcfg_vcore_rmb;
		break;
	case PW_REG_VLPCFG_VRF18_RMB:
		val = pwrctrl->reg_vlpcfg_vrf18_rmb;
		break;
	case PW_REG_VLPCFG1_APSRC_RMB:
		val = pwrctrl->reg_vlpcfg1_apsrc_rmb;
		break;
	case PW_REG_VLPCFG1_DDREN_RMB:
		val = pwrctrl->reg_vlpcfg1_ddren_rmb;
		break;
	case PW_REG_VLPCFG1_EMI_RMB:
		val = pwrctrl->reg_vlpcfg1_emi_rmb;
		break;
	case PW_REG_VLPCFG1_INFRA_RMB:
		val = pwrctrl->reg_vlpcfg1_infra_rmb;
		break;
	case PW_REG_VLPCFG1_PMIC_RMB:
		val = pwrctrl->reg_vlpcfg1_pmic_rmb;
		break;
	case PW_REG_VLPCFG1_SRCCLKENA_MB:
		val = pwrctrl->reg_vlpcfg1_srcclkena_mb;
		break;
	case PW_REG_VLPCFG1_VCORE_RMB:
		val = pwrctrl->reg_vlpcfg1_vcore_rmb;
		break;
	case PW_REG_VLPCFG1_VRF18_RMB:
		val = pwrctrl->reg_vlpcfg1_vrf18_rmb;
		break;

	/* SPM_EVENT_CON_MISC */
	case PW_REG_SRCCLKEN_FAST_RESP:
		val = pwrctrl->reg_srcclken_fast_resp;
		break;
	case PW_REG_CSYSPWRUP_ACK_MASK:
		val = pwrctrl->reg_csyspwrup_ack_mask;
		break;

	/* SPM_SRC_MASK_17 */
	case PW_REG_SPM_SW_VCORE_RMB:
		val = pwrctrl->reg_spm_sw_vcore_rmb;
		break;
	case PW_REG_SPM_SW_PMIC_RMB:
		val = pwrctrl->reg_spm_sw_pmic_rmb;
		break;

	/* SPM_SRC_MASK_18 */
	case PW_REG_SPM_SW_SRCCLKENA_MB:
		val = pwrctrl->reg_spm_sw_srcclkena_mb;
		break;

	/* SPM_WAKE_MASK*/
	case PW_REG_WAKEUP_EVENT_MASK:
		val = pwrctrl->reg_wakeup_event_mask;
		break;

	/* SPM_WAKEUP_EVENT_EXT_MASK */
	case PW_REG_EXT_WAKEUP_EVENT_MASK:
		val = pwrctrl->reg_ext_wakeup_event_mask;
		break;
	default:
		ERROR("%s: %d is undefined!!!\n", __func__, index);
	}
	return val;
}

unsigned int get_spm_last_wakesta(uint64_t target)
{
	unsigned int val = 0;
	struct wake_status *wake_sta = NULL;

	spm_conservation_get_result(&wake_sta);

	if (!wake_sta)
		return 0;

	switch (target) {
	case WAKE_STA_R12:
		val = wake_sta->tr.comm.r12;
		break;
	case WAKE_STA_DEBUG_FLAG:
		val = wake_sta->tr.comm.debug_flag;
		break;
	default:
		break;
	}

	return val;
}

unsigned int get_spm_last_dbgsta(struct dbg_ctrl *dbgctrl,
				 uint64_t target)
{
	unsigned int val = 0;

	switch (target) {
	case DBG_CTRL_COUNT:
		val = dbgctrl->count;
		break;
	case DBG_CTRL_DURATION:
		val = dbgctrl->duration;
		break;
	default:
		break;
	}

	return val;
}

uint64_t mt_spm_dbg_dispatcher(u_register_t lp_id, u_register_t act,
			       u_register_t arg1, u_register_t arg2,
			       void *handle, struct smccc_res *smccc_ret)
{
	uint64_t ret = 0;
	struct constraint_status d_con;
	struct resource_req_status d_req;
	struct mt_lp_resource_user *res_user;

	d_con.cond_res = NULL;

	switch (lp_id) {
	case MT_SPM_DBG_SMC_UID_IDLE_PWR_CTRL:
		do {
			struct spm_lp_scen *spmlp;

			mt_spm_idle_generic_get_spm_lp(&spmlp);
			if (!spmlp)
				break;
			if (act & MT_LPM_SMC_ACT_GET)
				ret = load_pwr_ctrl(spmlp->pwrctrl, arg1);
			else if (act & MT_LPM_SMC_ACT_SET)
				save_pwr_ctrl(spmlp->pwrctrl, arg1, arg2);
		} while (0);
		break;
	case MT_SPM_DBG_SMC_UID_IDLE_CNT:
		do {
			struct rc_common_state st;

			st.id = MT_RM_CONSTRAINT_ID_ALL;
			st.act = act;
			st.type = CONSTRAINT_GET_ENTER_CNT;
			st.value = (void *)&d_con;
			d_con.enter_cnt = 0;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = d_con.enter_cnt;
		} while (0);
		break;
	case MT_SPM_DBG_SMC_UID_SUSPEND_PWR_CTRL:
		do {
			struct spm_lp_scen *spmlp;

			mt_spm_suspend_get_spm_lp(&spmlp);
			if (!spmlp)
				break;
			if (act & MT_LPM_SMC_ACT_GET)
				ret = load_pwr_ctrl(spmlp->pwrctrl, arg1);
			else if (act & MT_LPM_SMC_ACT_SET)
				save_pwr_ctrl(spmlp->pwrctrl, arg1, arg2);
		} while (0);
		break;
	case MT_SPM_DBG_SMC_UID_SUSPEND_DBG_CTRL:
		do {
			struct spm_lp_scen *spmlp;

			mt_spm_suspend_get_spm_lp(&spmlp);
			if (!spmlp)
				break;
			if (act & MT_LPM_SMC_ACT_GET)
				ret = get_spm_last_dbgsta(spmlp->dbgctrl, arg1);
		} while (0);
		break;
	case MT_SPM_DBG_SMC_UID_FS:
		if (act & MT_LPM_SMC_ACT_GET)
			ret = get_spm_last_wakesta(arg1);
		break;
	case MT_SPM_DBG_SMC_UID_RC_SWITCH:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_GET_VALID;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = IS_MT_RM_RC_READY(d_con.is_valid) ? 1 : 0;
		}  else {
			d_con.is_valid = MT_SPM_RC_VALID_SW;
			contraint_update_status((unsigned int)arg1,
						(unsigned int)act,
						CONSTRAINT_UPDATE_VALID,
						(void *)&d_con);
		}
		break;
	case MT_SPM_DBG_SMC_UID_COND_CHECK:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_GET_VALID;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = !!(d_con.is_valid &
				MT_SPM_RC_VALID_COND_CHECK);
		} else {
			d_con.is_valid = MT_SPM_RC_VALID_COND_CHECK;
			contraint_update_status((unsigned int)arg1,
						(unsigned int)act,
						CONSTRAINT_UPDATE_VALID,
						(void *)&d_con);
		}
		break;
	case MT_SPM_DBG_SMC_UID_COND_BLOCK:
		d_con.id = arg1;
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_COND_BLOCK;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = d_con.is_cond_block;
		}
		break;

	case MT_SPM_DBG_SMC_UID_DUMP_PLL:
		d_con.id = arg1;
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_COND_BLOCK;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = d_con.all_pll_dump;
		}
		break;

	case MT_SPM_DBG_SMC_UID_BLOCK_LATCH:
		if (!(act & MT_LPM_SMC_ACT_GET)) {
			d_con.is_valid = MT_SPM_RC_VALID_COND_LATCH;
			contraint_update_status((unsigned int)arg1,
						(unsigned int)act,
						CONSTRAINT_UPDATE_VALID,
						(void *)&d_con);
		}
		break;
	case MT_SPM_DBG_SMC_UID_BLOCK_DETAIL:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			d_con.cond_res = NULL;
			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_GET_COND_BLOCK_DETAIL;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
#if PLAT_SPM_COND_MAX > 0
			if (d_con.cond_res &&
			   (arg2 < PLAT_SPM_COND_MAX))
#else
			if (d_con.cond_res)
#endif
				ret = d_con.cond_res->table_cg[arg2];
			else
				ret = 0;
		}
		break;
	case MT_SPM_DBG_SMC_UID_RC_CNT:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_GET_ENTER_CNT;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = d_con.enter_cnt;
		}
		break;
	case MT_SPM_DBG_SMC_UID_RES_REQ:
		d_req.id = arg1;
		d_req.val = arg2;
		res_user = get_spm_res_user();
		if (!res_user)
			break;
		if (act & MT_LPM_SMC_ACT_SET) {
			if (res_user->request)
				res_user->request(res_user, 1 << d_req.val);
		} else if (act & MT_LPM_SMC_ACT_CLR) {
			if (res_user->release)
				res_user->release(res_user);
		}
		break;
	case MT_SPM_DBG_SMC_UID_RES_USER_NUM:
		d_req.id = arg1;
		if (act & MT_LPM_SMC_ACT_GET) {
			mt_lp_rq_get_status(PLAT_RQ_USER_NUM, &d_req);
			ret = d_req.val;
		}
		break;
	case MT_SPM_DBG_SMC_UID_RES_USER_VALID:
		d_req.id = arg1;
		d_req.val = arg2;
		if (act & MT_LPM_SMC_ACT_GET) {
			mt_lp_rq_get_status(PLAT_RQ_USER_VALID, &d_req);
			ret = d_req.val;
		} else if (act & MT_LPM_SMC_ACT_SET)
			mt_lp_rq_update_status(PLAT_RQ_USER_VALID, &d_req);
		break;
	case MT_SPM_DBG_SMC_UID_RES_USER_NAME:
		d_req.id = arg1;
		if (act & MT_LPM_SMC_ACT_GET) {
			mt_lp_rq_get_status(PLAT_RQ_PER_USER_NAME, &d_req);
			ret = d_req.val;
		}
		break;
	case MT_SPM_DBG_SMC_UID_RES_USAGE:
		d_req.id = arg1;
		if (act & MT_LPM_SMC_ACT_GET) {
			mt_lp_rq_get_status(PLAT_RQ_REQ_USAGE, &d_req);
			ret = d_req.val;
		}
		break;
	case MT_SPM_DBG_SMC_UID_RES_NUM:
		d_req.id = arg1;
		if (act & MT_LPM_SMC_ACT_GET) {
			mt_lp_rq_get_status(PLAT_RQ_REQ_NUM, &d_req);
			ret = d_req.val;
		}
		break;
	case MT_SPM_DBG_SMC_UID_DOE_RC:
		{
			d_con.is_valid = MT_SPM_RC_VALID_SW;
			contraint_update_status((unsigned int)arg1,
						(unsigned int)act,
						CONSTRAINT_UPDATE_VALID,
						(void *)&d_con);
		}
		break;
	case MT_SPM_DBG_SMC_UID_RC_COND_CTRL:
		contraint_update_status((unsigned int)arg1,
					(unsigned int)act,
					CONSTRAINT_UPDATE_COND_CHECK,
					(void *)&arg2);
		break;
	case MT_SPM_DBG_SMC_UID_RC_RES_CTRL:
		d_con.is_valid = MT_SPM_RC_VALID_RESIDNECY;

		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_GET_VALID;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = !!(d_con.is_valid & MT_SPM_RC_VALID_RESIDNECY);
		} else {
			contraint_update_status((unsigned int)arg1,
						(unsigned int)act,
						CONSTRAINT_UPDATE_VALID,
						(void *)&d_con);
			/* if clear constraints residency checking
			 * and also clear residency value
			 */
			if (act & MT_LPM_SMC_ACT_CLR) {
				contraint_update_status((unsigned int)arg1,
							(unsigned int)act,
							CONSTRAINT_RESIDNECY,
							(void *)&d_con);
			}
		}
		break;
	case MT_SPM_DBG_SMC_UID_RC_RES_INFO:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct rc_common_state st;

			st.id = arg1;
			st.act = act;
			st.type = CONSTRAINT_GET_RESIDNECY;
			st.value = (void *)&d_con;
			mt_lp_rm_get_status(PLAT_RC_STATUS, &st);
			ret = (uint64_t)d_con.residency;
		}
		break;
	case MT_SPM_DBG_SMC_UID_RC_BBLPM:
		contraint_do_valid((unsigned int)arg1, (unsigned int)act,
				    MT_SPM_RC_VALID_XSOC_BBLPM, &d_con,
				    (unsigned int *)&ret);
		break;
	case MT_SPM_DBG_SMC_UID_RC_TRACE:
		contraint_do_valid((unsigned int)arg1, (unsigned int)act,
				    MT_SPM_RC_VALID_TRACE_EVENT, &d_con,
				    (unsigned int *)&ret);
		break;
	case MT_SPM_DBG_SMC_UID_RC_TRACE_TIME:
		contraint_do_valid((unsigned int)arg1, (unsigned int)act,
				    MT_SPM_RC_VALID_TRACE_TIME, &d_con,
				    (unsigned int *)&ret);
		break;
	case MT_SPM_DBG_SMC_HWCG_NUM:
		if (act & MT_LPM_SMC_ACT_GET) {
			unsigned int type = (unsigned int)arg2;

			if (type == 1)
				ret = (uint64_t)spm_hwcg_setting_num();
			else
				ret = (uint64_t)spm_hwcg_num();
		}
		break;
	case MT_SPM_DBG_SMC_HWCG_STATUS:
		if (act & MT_LPM_SMC_ACT_GET) {
			unsigned int idx = (unsigned int)arg1;
			enum spm_hwcg_setting type =
					(enum spm_hwcg_setting)arg2;

			ret = (uint64_t)spm_hwcg_get_status(idx, type);
		}
		break;
	case MT_SPM_DBG_SMC_HWCG_SETTING:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct spm_hwcg_sta sta;
			unsigned int idx = (unsigned int)arg1;
			enum spm_hwcg_setting type =
					(enum spm_hwcg_setting)arg2;

			spm_hwcg_get_setting_by_index(idx, HWCG_STA_MASK,
							type, &sta);
			ret = (uint64_t)sta.sta;
		} else if (act & MT_LPM_SMC_ACT_SET) {
			unsigned int idx =
				(unsigned int)(arg1 >> 32 & 0xffffffff);
			enum spm_hwcg_setting type =
				(enum spm_hwcg_setting)(arg1 & 0xffffffff);
			unsigned int val = (unsigned int)arg2;

			spm_hwcg_ctrl_by_index(idx, type, 1, val);
		} else if (act & MT_LPM_SMC_ACT_CLR) {
			unsigned int idx =
				(unsigned int)(arg1 >> 32 & 0xffffffff);
			enum spm_hwcg_setting type =
				(enum spm_hwcg_setting)(arg1 & 0xffffffff);
			unsigned int val = (unsigned int)arg2;

			spm_hwcg_ctrl_by_index(idx, type, 0, val);
		}
		break;
	case MT_SPM_DBG_SMC_HWCG_DEF_SETTING:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct spm_hwcg_sta sta;
			unsigned int idx = (unsigned int)arg1;
			enum spm_hwcg_setting type =
					(enum spm_hwcg_setting)arg2;

			spm_hwcg_get_setting_by_index(idx,
				HWCG_STA_DEFAULT_MASK, type, &sta);
			ret = (uint64_t)sta.sta;
		}
		break;
	case MT_SPM_DBG_SMC_HWCG_RES_NAME:
		if (act & MT_LPM_SMC_ACT_GET) {
			#define HWCG_RES_NAME_LEN	(8)
			char name[HWCG_RES_NAME_LEN];
			unsigned int idx = (unsigned int)arg1;
			uint64_t tran = 0;

			memset(name, 0, HWCG_RES_NAME_LEN);
			if (spm_hwcg_name(idx, name, HWCG_RES_NAME_LEN) > 0) {
				int i = 0;

				for (i = 0; i < HWCG_RES_NAME_LEN; ++i) {
					tran = (uint64_t)(name[i]&0xFF);
					ret |= (tran  << (i<<3));
				}
			} else
				ret = 0;
		}
		break;
	case MT_SPM_DBG_SMC_PERI_REQ_NUM:
		if (act & MT_LPM_SMC_ACT_GET) {
			unsigned int type = (unsigned int)arg2;

			if (type == 1)
				ret = (uint64_t)spm_peri_req_setting_num();
			else
				ret = (uint64_t)spm_peri_req_num();
		}
		break;
	case MT_SPM_DBG_SMC_PERI_REQ_STATUS:
		if (act & MT_LPM_SMC_ACT_GET) {
			unsigned int idx = (unsigned int)arg1;
			enum spm_peri_req_status type =
					(enum spm_peri_req_status)arg2;

			ret = (uint64_t)spm_peri_req_get_status(idx, type);
		}
		break;
	case MT_SPM_DBG_SMC_PERI_REQ_SETTING:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct spm_peri_req_sta sta;
			unsigned int idx = (unsigned int)arg1;

			spm_peri_req_get_setting_by_index(idx,
					PERI_REQ_STA_MASK, &sta);
			ret = (uint64_t)sta.sta;
		} else if (act & MT_LPM_SMC_ACT_SET) {
			unsigned int idx =
				(unsigned int)(arg1 >> 32 & 0xffffffff);
			unsigned int val = (unsigned int)arg2;

			spm_peri_req_ctrl_by_index(idx, 1, val);
		} else if (act & MT_LPM_SMC_ACT_CLR) {
			unsigned int idx =
				(unsigned int)(arg1 >> 32 & 0xffffffff);
			unsigned int val = (unsigned int)arg2;

			spm_peri_req_ctrl_by_index(idx, 0, val);
		}
		break;
	case MT_SPM_DBG_SMC_PERI_REQ_DEF_SETTING:
		if (act & MT_LPM_SMC_ACT_GET) {
			struct spm_peri_req_sta sta;
			unsigned int idx = (unsigned int)arg1;

			spm_peri_req_get_setting_by_index(idx,
					PERI_REQ_STA_DEFAULT_MASK, &sta);
			ret = (uint64_t)sta.sta;
		}
		break;
	case MT_SPM_DBG_SMC_PERI_REQ_RES_NAME:
		if (act & MT_LPM_SMC_ACT_GET) {
			#define PERI_REQ_NAME_LEN	(16)
			#define PERI_REQ_NAME_LEN_SMC	(8)
			char name[PERI_REQ_NAME_LEN];
			unsigned int idx = (unsigned int)arg1;
			uint64_t tran = 0;
			static int idx_prev = -1;

			memset(name, 0, PERI_REQ_NAME_LEN);
			if (spm_peri_req_name(idx, name, PERI_REQ_NAME_LEN)
					     > 0) {
				unsigned int i = 0;
				unsigned int j = 0;
				uint64_t ret_array[2] = {0};

				for (i = 0; i < PERI_REQ_NAME_LEN; ++i) {
					if (i == PERI_REQ_NAME_LEN_SMC)
						++j;
					tran = (uint64_t)(name[i]&0xFF);
					ret_array[j] |= (tran  <<
					((i -
					(PERI_REQ_NAME_LEN_SMC * j))<<3));
					if (name[i] == '\0')
						break;
				}
				ret = ret_array[((idx != idx_prev)?0:1)];
			} else
				ret = 0;

			idx_prev = idx;
		}
		break;
	case MT_SPM_DBG_SMC_PERI_REQ_STATUS_RAW:
		if (act & MT_LPM_SMC_ACT_GET) {
#define RAW_DATA_TYPE_SHIFT	8
#define RAW_DATA_IDX_SHIFT	4
#define RAW_TYPE_MASK	0xf
#define RAW_VALUE_MASK	0xf
#define RAW_DATA_NUM    (0 << RAW_DATA_IDX_SHIFT)
#define RAW_DATA_NAME   (1 << RAW_DATA_IDX_SHIFT)
#define RAW_DATA_STA    (2 << RAW_DATA_IDX_SHIFT)
			unsigned int idx = (unsigned int)arg2 & RAW_VALUE_MASK;
			unsigned int type = ((unsigned int)arg2 >>
					RAW_DATA_IDX_SHIFT) & RAW_TYPE_MASK;
			char name[PERI_REQ_NAME_LEN];
			uint64_t tran = 0;

			memset(name, 0, PERI_REQ_NAME_LEN);
			ret = spm_peri_req_get_status_raw(type, idx, name,
							PERI_REQ_NAME_LEN);
			if (type == 1 && ret > 0) {
				int i = 0;

				ret = 0;
				for (i = 0; i < PERI_REQ_NAME_LEN; ++i) {
					tran = (uint64_t)(name[i]&0xFF);
					ret |= (tran  << (i<<3));
				}
			}
		}
		break;
	case MT_SPM_DBG_SMC_UID_RC_NOTIFY_CTRL:
		contraint_do_valid((unsigned int)arg1, (unsigned int)act,
				MT_SPM_RC_VALID_NOTIFY, &d_con,
				(unsigned int *)&ret);
		break;
	case MT_SPM_DBG_SMC_VCORE_LP_ENABLE:
		if (act & MT_LPM_SMC_ACT_SET) {
			bool lp_en = (bool)arg1;

			set_vcore_lp_enable(lp_en);
		} else if (act & MT_LPM_SMC_ACT_GET) {
			ret = get_vcore_lp_enable();
		}
		break;
	case MT_SPM_DBG_SMC_VSRAM_LP_ENABLE:
		if (act & MT_LPM_SMC_ACT_SET) {
			bool lp_en = (bool)arg1;

			set_vsram_lp_enable(lp_en);
		} else if (act & MT_LPM_SMC_ACT_GET) {
			ret = get_vsram_lp_enable();
		}
		break;
	case MT_SPM_DBG_SMC_VSRAM_LP_VOLT:
		if (act & MT_LPM_SMC_ACT_SET) {
			unsigned int volt = (unsigned int)arg1;

			set_vsram_lp_volt(volt);
		} else if (act & MT_LPM_SMC_ACT_GET) {
			ret = get_vsram_lp_volt();
		}
		break;
	case MT_SPM_DBG_SMC_SUSPEND_PWR_STAT:
		do {
			struct spm_lp_scen *spmlp;

			mt_spm_suspend_get_spm_lp(&spmlp);
			if (!spmlp)
				break;
			if (act & MT_LPM_SMC_ACT_GET)
				ret = mt_spm_get_lp_stat(spmlp->lpstat,
							 arg1,
							 arg2);
		} while (0);
		break;
	case MT_SPM_DBG_SMC_IDLE_PWR_STAT:
		do {
			struct spm_lp_scen *spmlp;

			mt_spm_idle_generic_get_spm_lp(&spmlp);
			if (!spmlp)
				break;
			if (act & MT_LPM_SMC_ACT_GET)
				ret = mt_spm_get_lp_stat(spmlp->lpstat,
							 arg1, arg2);
		} while (0);
		break;
	case MT_SPM_DBG_SMC_LP_REQ_STAT:
		if (act & MT_LPM_SMC_ACT_GET)
			ret = mt_get_lp_scenario_status();
		break;
	case MT_SPM_DBG_SMC_COMMON_SODI_CTRL:
#ifdef MT_SPM_COMMON_SODI_SUPPORT
		if (act & MT_LPM_SMC_ACT_SET) {
			bool lp_en = (bool)arg1;

			mt_spm_common_sodi_en(lp_en);
		} else if (act & MT_LPM_SMC_ACT_GET) {
			uint32_t pcm_flags = 0;

			mt_spm_common_sodi_get_spm_pcm_flag(&pcm_flags, 0);
			if (pcm_flags & SPM_FLAG_ENABLE_COMMON_SODI5)
				ret = 1;
			else
				ret = 0;

		}
#else
		ret = 0;
#endif
		break;
	case MT_SPM_DBG_SMC_SPM_TIMESTAMP:
		if (act & MT_LPM_SMC_ACT_GET) {
			unsigned int index = (unsigned int)arg1;

			if (index < SPM_SRAM_TIMESTAMP_SIZE)
				ret = mmio_read_32(SPM_SRAM_TIMESTAMP_START +
						  (index * 4));
			else
				ret = 0;
		}
		break;
	case MT_SPM_DBG_SMC_SPM_TIMESTAMP_SIZE:
		if (act & MT_LPM_SMC_ACT_GET)
			ret = SPM_SRAM_TIMESTAMP_SIZE;
		break;
	case MT_SPM_DBG_SMC_UID_COMMON_SODI_PWR_CTRL:
#ifdef MT_SPM_COMMON_SODI_SUPPORT
		do {
			struct spm_lp_scen *spmlp;

			mt_spm_common_sodi_get_spm_lp(&spmlp);
			if (!spmlp)
				break;
			if (act & MT_LPM_SMC_ACT_GET)
				ret = load_pwr_ctrl(spmlp->pwrctrl, arg1);
			else if (act & MT_LPM_SMC_ACT_SET)
				save_pwr_ctrl(spmlp->pwrctrl, arg1, arg2);
		} while (0);
#else
		ret = 0;
#endif
		break;
	default:
		break;
	}
	return ret;
}

int mt_spm_dbg_dispatcher_init(void)
{
	mt_lpm_dispatcher_registry(MT_LPM_SMC_USER_SPM_DBG,
				   mt_spm_dbg_dispatcher);
	return 0;
}
