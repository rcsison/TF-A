/*
 * Copyright (c) 2025, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <common/tbbr/tbbr_img_def.h>
#include <plat/common/platform.h>
#include <services/bl31_lfa.h>
#include <services/lfa_svc.h>
#include <services/rmmd_rmm_lfa.h>
#include <smccc_helpers.h>

static uint32_t lfa_component_count;
static plat_lfa_component_info_t *lfa_components;
static struct lfa_activation current_activation;

void lfa_reset_activation(void)
{
	memset(&current_activation, 0, sizeof(current_activation));
	current_activation.component_id = U(0xFFFFFFFF);
	current_activation.prime_status = PRIME_NONE;
}

static void lfa_initialize_components(void)
{
	lfa_component_count = plat_lfa_get_components(&lfa_components);

	if (lfa_component_count <= 0U || lfa_components == NULL) {
		/* unlikely to reach here */
		ERROR("Invalid LFA component setup: count = %u\n",
		      lfa_component_count);
	}
}

static void lfa_set_fw_active_pending(uint32_t fw_seq_id)
{
	/*
	 * check the presence of update of the given image_id in the
	 * platform specific way.
	 */
	bool fw_update_available = is_plat_fw_update_available(fw_seq_id);

	lfa_components[fw_seq_id].activation_pending = fw_update_available;
}

static int lfa_cancel(uint32_t component_id)
{
	int ret = LFA_SUCCESS;

	if (lfa_component_count == 0U) {
		return LFA_WRONG_STATE;
	}

	/* Check if component ID is in range. */
	if (component_id >= lfa_component_count) {
		return LFA_INVALID_PARAMETERS;
	}

	ret = plat_lfa_cancel(component_id);
	if (ret != LFA_SUCCESS) {
		return LFA_BUSY;
	}

	/* TODO: add proper termination prime and activate phases */
	lfa_reset_activation();

	return ret;
}

int lfa_setup(void)
{
	return LFA_SUCCESS;
}

uint64_t lfa_smc_handler(uint32_t smc_fid, u_register_t x1, u_register_t x2,
			 u_register_t x3, u_register_t x4, void *cookie,
			 void *handle, u_register_t flags)
{
	uint64_t retx1, retx2;
	uint8_t *uuid_p;
	int ret;

	/**
	 * TODO: Acquire serialization lock.
	 */
	switch (smc_fid) {
	case LFA_VERSION:
		SMC_RET1(handle, LFA_VERSION_VAL);
		break;

	case LFA_FEATURES:
		SMC_RET1(handle, is_lfa_fid(x1) ? LFA_SUCCESS : LFA_NOT_SUPPORTED);
		break;

	case LFA_GET_INFO:
		if (x1 == 0U) {
			if (lfa_component_count == 0U) {
				lfa_initialize_components();
				lfa_reset_activation();
			}
			SMC_RET3(handle, LFA_SUCCESS, lfa_component_count, 0);
		} else {
			SMC_RET1(handle, LFA_INVALID_PARAMETERS);
		}
		break;

	case LFA_GET_INVENTORY:
		if (lfa_component_count == 0U) {
			SMC_RET1(handle, LFA_WRONG_STATE);
		}

		/*
		 * Check if fw_seq_id is in range. LFA_GET_INFO must be called first to scan
		 * platform firmware and create a valid number of firmware components.
		 */
		if (x1 >= lfa_component_count) {
			SMC_RET1(handle, LFA_INVALID_PARAMETERS);
		}

		/*
		 * grab the UUID of asked fw_seq_id and set the return UUID
		 * variables
		 */
		uuid_p = (uint8_t *)&lfa_components[x1].uuid;
		memcpy(&retx1, uuid_p, sizeof(uint64_t));
		memcpy(&retx2, uuid_p + sizeof(uint64_t), sizeof(uint64_t));

		/*
		 * check the given fw_seq_id's update available
		 * and accordingly set the active_pending flag
		 */
		lfa_set_fw_active_pending((uint32_t)x1);

		if (lfa_components[x1].activator != NULL) {
			INFO("Component %lu supports live activation:\n", x1);
			INFO("  Activation pending: %s\n",
					lfa_components[x1].activation_pending ?
					"true" : "false");
		} else {
			INFO("Component %ld does not support live activation:\n", x1);
		}

		INFO("x1 = 0x%016lx, x2 = 0x%016lx\n", retx1, retx2);

		SMC_RET4(handle, LFA_SUCCESS, retx1, retx2,
			 (uint64_t)((lfa_components[x1].activator == NULL) ? 0U : 1U) |
			 (uint64_t)(lfa_components[x1].activation_pending) << 1 |
			 (uint64_t)(lfa_components[x1].activator->may_reset_cpu) << 2 |
			 (uint64_t)!(lfa_components[x1].activator->cpu_rendezvous_required) << 3);
		break;

	case LFA_PRIME:
		break;

	case LFA_ACTIVATE:
		break;

	case LFA_CANCEL:
		ret = lfa_cancel(x1);
		SMC_RET1(handle, ret);
		break;

	default:
		WARN("Unimplemented LFA Service Call: 0x%x\n", smc_fid);
		SMC_RET1(handle, SMC_UNK);
		break; /* unreachable */

	}

	SMC_RET1(handle, SMC_UNK);

	return 0;
}
