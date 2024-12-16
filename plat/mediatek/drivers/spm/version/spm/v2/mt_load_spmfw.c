/*
 * Copyright (c) 2025, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <inttypes.h>
#include <stdio.h>

#include <lpm_v2/mt_lp_rm.h>
#include <lpm_v2/mt_lpm_smc.h>
#include <mt_spm_common.h>
#include <mt_spm_constraint.h>

#include <common/debug.h>

#include <mtk_mmap_pool.h>
#include <spm/inc/mt_spm_ver.h>

#define MT_SPM_FW_LOAD2RAM	BIT(0)
#define MT_SPM_FW_TYPE_SET	BIT(1)
#define MT_SPM_FW_KICKED	BIT(2)
#define MT_SPM_FW_RUNNING	BIT(3)

#define IS_SPMFW_READY() \
	((spm_status & (MT_SPM_FW_LOAD2RAM | MT_SPM_FW_TYPE_SET)) \
	== (MT_SPM_FW_LOAD2RAM | MT_SPM_FW_TYPE_SET))

#define IS_SPM_STATUS(st) \
	(spm_status & st)


#define SPM_STATUS_SET(st)	({ spm_status |= st; })
#define SPM_STATUS_CLR(st)	({ spm_status &= ~st; })

#define SPM_STATUS_SET_LOCK(st) ({ \
		spm_lock_get(); \
		spm_status |= st; \
		spm_lock_release(); })
#define SPM_STATUS_CLR_LOCK(st) ({ \
		spm_lock_get(); \
		spm_status &= ~st; \
		spm_lock_release(); })

#define SPM_FW_MAGIC		0x53504D33

static unsigned int spm_status;
static struct load_pcm_fw_t *load_fw;

enum {
	SPM_FIRMWARE_STATUS_NOT_LOADED = 0,
	SPM_FIRMWARE_STATUS_LOADED,
	SPM_FIRMWARE_STATUS_LOADED_KICKED,
};

static uint64_t spm_base_addr;
static uint64_t spm_base_size;

#pragma pack(push)
#pragma pack(2)
struct spm_fw_header {
	unsigned int magic;
	unsigned int size;
	char name[56];
};
#pragma pack(pop)

uint64_t spm_load_firmware_status(void)
{
	uint64_t b_ret = 0;

	if (IS_SPMFW_READY()) {
		if (!load_fw || !load_fw->is_fw_running)
			return b_ret;

		b_ret = SPM_FIRMWARE_STATUS_LOADED;
		if (load_fw->is_fw_running())
			b_ret = SPM_FIRMWARE_STATUS_LOADED_KICKED;
	}
	return b_ret;
}

static int spm_firmware_reset(void)
{
	int ret = 0;
	struct pcm_desc *pcmdesc = NULL;

	spm_lock_get();
	do {
		SPM_STATUS_CLR(MT_SPM_FW_TYPE_SET);

		if (!IS_SPM_STATUS(MT_SPM_FW_LOAD2RAM)) {
			ret = MT_SPM_ERR_NO_FW_LOAD;
			break;
		}
		if (!load_fw || !load_fw->dyna_load_pcm || !load_fw->fw_init) {
			ret = MT_SPM_ERR_INVALID;
			break;
		}
		if (load_fw->dyna_load_pcm->ready)
			pcmdesc = &(load_fw->dyna_load_pcm->desc);
		else {
			ret = MT_SPM_ERR_FW_NOT_FOUND;
			break;
		}

		load_fw->fw_init(pcmdesc);

		SPM_STATUS_SET(MT_SPM_FW_TYPE_SET);
	} while (0);
	spm_lock_release();

	return ret;
}

#ifndef CONSTRAINT_ID_ALL
#define CONSTRAINT_ID_ALL	0xff
#endif

int spm_firmware_restart(unsigned int force, void *pwrctrl)
{
	int b_ret = 0;
	unsigned int is_fw_running;
	struct rc_common_state notify;
	struct constraint_status d_con;

	/* If spm won't be kicked to run when feature not ready */
#ifdef MTK_PLAT_SPM_UNSUPPORT
	return MT_SPM_ERR_FW_NOT_FOUND;
#endif
	if (!load_fw || !load_fw->is_fw_running)
		return MT_SPM_ERR_INVALID;

	is_fw_running = load_fw->is_fw_running();

	if (!force && is_fw_running)
		return MT_SPM_ERR_RUNNING;

	SPM_STATUS_CLR_LOCK(MT_SPM_FW_KICKED);

	if (!is_fw_running ||
		(force & SPM_FW_FORCE_RESET)) {
		b_ret = spm_firmware_reset();
		if (b_ret)
			return b_ret;
	}

	if (!load_fw->fw_run)
		return MT_SPM_ERR_INVALID;

	load_fw->fw_run((!is_fw_running ||
			!!(force & SPM_FW_FORCE_RESET)), pwrctrl);

	is_fw_running = load_fw->is_fw_running();

	if (is_fw_running)
		notify.act = MT_LPM_SMC_ACT_SET;
	else
		notify.act = MT_LPM_SMC_ACT_CLR;

	notify.id = CONSTRAINT_ID_ALL;
	notify.type = CONSTRAINT_UPDATE_VALID;
	d_con.is_valid = MT_SPM_RC_VALID_FW;
	notify.value = (void *)&d_con;

	mt_lp_rm_do_update(-1, PLAT_RC_STATUS, &notify);

	SPM_STATUS_SET_LOCK(MT_SPM_FW_KICKED);

	return 0;
}

int spm_firmware_type_get(void)
{
	return SPMFW_DEFAULT_TYPE;
}

void spm_firmware_init(uint64_t addr, uint64_t size)
{
	spm_base_addr = addr;
	spm_base_size = size;

	spm_firmware_restart(0, NULL);
}

void register_load_fw(struct load_pcm_fw_t *loadfw)
{
	load_fw = loadfw;
}
