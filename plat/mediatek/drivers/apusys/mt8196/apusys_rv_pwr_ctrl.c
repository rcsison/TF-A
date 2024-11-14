/*
 * Copyright (c) 2024, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>

#include <common/debug.h>
#include <drivers/delay_timer.h>
#include <lib/mmio.h>

#include "apusys_power.h"
#include "apusys_rv.h"
#include "apusys_rv_pwr_ctrl.h"

#define RPC_POWER_OFF_TIMEOUT_CNT	(100000) /* 100ms */

int apu_infra_lock(uint32_t op, enum apu_infra_bit_id id)
{
	uint32_t timeout_cnt = 0;
	uint32_t timeout = 1000000;

	if (op == APU_PWR_ON)
		mmio_write_32(APU_INFRA_HW_SEM, BIT(id));
	else if (op == APU_PWR_OFF)
		mmio_write_32(APU_INFRA_HW_SEM, BIT(id + APU_INFRA_BIT_OFF));

	if (op == APU_PWR_OFF)
		goto end;

	while ((mmio_read_32(APU_INFRA_HW_SEM) & BIT(id)) != BIT(id)) {

		if (timeout_cnt++ >= timeout) {
			ERROR("%s apu infra hw sem lock fail, apu_infra_hwsem :0x%08x\n",
				__func__, mmio_read_32(APU_INFRA_HW_SEM));
			return -EBUSY;
		}

		mmio_write_32(APU_INFRA_HW_SEM, BIT(id));
		udelay(1);
	}
end:
	INFO("%s: op = %d, apu_infra_hwsem :0x%08x\n", __func__, op,
	      mmio_read_32(APU_INFRA_HW_SEM));
	return 0;
}

int apu_polling_rpc_pwr_off(void)
{
	int timeout_cnt = 0;
	int timeout = RPC_POWER_OFF_TIMEOUT_CNT;

	while (mmio_read_32(APU_RPC_STATUS) & APU_RPC_STATUS_BIT) {
		if (timeout >= 0 && timeout_cnt++ >= timeout) {
			ERROR("%s: rpc power off timeout, (APU RPC STATUS: 0x%08x)", __func__,
			       mmio_read_32(APU_RPC_STATUS));
			return -ETIMEDOUT;
		}
		udelay(1);
	}
	return 0;
}

int apu_infra_check_last_pwr_vote(enum apu_infra_bit_id id)
{
	int pwr_total_cnt = mmio_read_32(APU_INFRA_STATUS);

	pwr_total_cnt = (~pwr_total_cnt) & APU_INFRA_STATUS_MASK;

	if (pwr_total_cnt == BIT(id))
		return 1;

	return 0;
}

void apu_infra_ctrl(uint32_t op, enum apu_infra_bit_id id)
{
	if (op == APU_PWR_ON)
		mmio_write_32(APU_INFRA_DISABLE, BIT(id));
	else if (op == APU_PWR_OFF)
		mmio_write_32(APU_INFRA_ENABLE, BIT(id));
	else
		ERROR("%s: Invalid operation\n", __func__);
}

int apu_hw_sema_ctl_per_mbox(uint32_t sem_ctrl_addr, uint32_t sem_sta_addr,
			     uint8_t usr_bit, uint8_t ctl, uint32_t timeout,
			     uint8_t bypass)
{
	uint32_t timeout_cnt = 0;
	uint8_t ctl_bit = 0;

	if (ctl == HW_SEM_GET)
		ctl_bit = 0x1;
	else if (ctl == HW_SEM_PUT)
		ctl_bit = 0x2;
	else
		return -EINVAL;

	/* return fail if semaphore currently not held by this user */
	if (ctl == HW_SEM_PUT && ((mmio_read_32(sem_sta_addr) & BIT(usr_bit)) == 0) && !bypass) {
		ERROR("%s release error: usr_bit:%d ctl:%d (sem_addr(0x%08x) = 0x%08x)\n",
			__func__, usr_bit, ctl, sem_sta_addr, mmio_read_32(sem_sta_addr));
		return -EINVAL;
	}

	mmio_write_32(sem_ctrl_addr, ctl_bit);

	if (ctl == HW_SEM_PUT)
		goto end;

	while ((mmio_read_32(sem_sta_addr) & BIT(usr_bit)) != BIT(usr_bit)) {
		if (timeout_cnt++ >= timeout) {
			if (timeout > 0)
				ERROR("%s timeout usr_bit:%d ctl:%d rnd:%d(addr(0x%08x)=0x%08x)\n",
					__func__, usr_bit, ctl, timeout_cnt,
					sem_sta_addr, mmio_read_32(sem_sta_addr));
			return -EBUSY;
		}

		mmio_write_32(sem_ctrl_addr, ctl_bit);
		udelay(1);
	}

end:
	return 0;
}

int apusys_rv_pwr_ctrl(uint32_t op)
{
	int ret = 0;
	uint32_t global_ref_cnt = 0;

	ret = apu_hw_sema_ctl_per_mbox(APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_SEMA0_CTRL,
		APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_SEMA0_STA, APU_HW_SEM_SYS_APMCU,
		HW_SEM_GET, HW_SEM_TIMEOUT, 0);

	if (ret) {
		ERROR("%s(%d): sem acquire timeout\n", __func__, op);
		return ret;
	}

	global_ref_cnt = mmio_read_32(APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_DUMMY);

	if (global_ref_cnt > 2) {
		ERROR("%s: global_ref_cnt(%d) > 2\n", __func__, global_ref_cnt);
	} else if (op == APU_PWR_OFF) {
		global_ref_cnt--;
		mmio_write_32(APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_DUMMY, global_ref_cnt);
		if (global_ref_cnt == 0)
			mmio_write_32(APU_MBOX_WKUP_CFG(11), 0);
	} else if (op == APU_PWR_ON) {
		global_ref_cnt++;
		mmio_write_32(APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_DUMMY, global_ref_cnt);
		if (global_ref_cnt == 1)
			mmio_write_32(APU_MBOX_WKUP_CFG(11), 1);
	}

	ret = apu_hw_sema_ctl_per_mbox(APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_SEMA0_CTRL,
		APU_MBOX(APU_HW_SEM_SYS_APMCU) + APU_MBOX_SEMA0_STA,
		APU_HW_SEM_SYS_APMCU, HW_SEM_PUT, HW_SEM_TIMEOUT, 0);

	if (ret)
		ERROR("%s(%d): sem release timeout\n", __func__, op);

	return ret;
}

int rv_iommu_hw_sem_trylock(void)
{
	int ret = 0;

	ret = apu_hw_sema_ctl_per_mbox(APU_MBOX(APU_HW_SEM_SYS_APMCU)
		+ APU_MBOX_SEMA1_CTRL, APU_MBOX(APU_HW_SEM_SYS_APMCU)
		+ APU_MBOX_SEMA1_STA, APU_HW_SEM_SYS_APMCU, HW_SEM_GET, 0, 0);

	return ret;
}

int rv_iommu_hw_sem_unlock(void)
{
	int ret = 0;

	ret = apu_hw_sema_ctl_per_mbox(APU_MBOX(APU_HW_SEM_SYS_APMCU)
		+ APU_MBOX_SEMA1_CTRL, APU_MBOX(APU_HW_SEM_SYS_APMCU)
		+ APU_MBOX_SEMA1_STA, APU_HW_SEM_SYS_APMCU, HW_SEM_PUT, 0, 0);

	return ret;
}

int release_scp_hw_sem(void)
{
	int ret = 0;

	ret = apu_hw_sema_ctl_per_mbox(APU_MBOX(APU_HW_SEM_SYS_SCP)
		+ APU_MBOX_SEMA0_CTRL, APU_MBOX(APU_HW_SEM_SYS_SCP)
		+ APU_MBOX_SEMA0_STA, APU_HW_SEM_SYS_SCP, HW_SEM_PUT, HW_SEM_TIMEOUT, 1);

	return ret;
}

int apu_hw_sema_ctl(uint32_t sem_addr, uint8_t usr_bit, uint8_t ctl, uint32_t timeout,
		    uint8_t bypass)
{
	uint32_t timeout_cnt = 0;
	uint8_t ctl_bit = 0;

	if (ctl == HW_SEM_GET)
		ctl_bit = usr_bit;
	else if (ctl == HW_SEM_PUT)
		ctl_bit = usr_bit + HW_SEM_PUT_BIT_SHIFT;
	else
		return -EINVAL;

	if (ctl == HW_SEM_PUT && ((mmio_read_32(sem_addr) & BIT(ctl_bit)) == 0) && !bypass) {
		ERROR("%s release error: usr_bit:%d ctl:%d (sem_addr(0x%08x) = 0x%08x)\n",
				__func__, usr_bit, ctl,	sem_addr, mmio_read_32(sem_addr));
		return -EINVAL;
	}

	mmio_write_32(sem_addr, BIT(ctl_bit));

	if (ctl == HW_SEM_PUT)
		goto end;

	while ((mmio_read_32(sem_addr) & BIT(ctl_bit)) >> ctl_bit != ctl) {
		if (timeout_cnt++ >= timeout) {
			if (timeout > 0)
				ERROR("%s timeout usr_bit:%d ctl:%d rnd:%d(addr(0x%08x)=0x%08x)\n",
					__func__, usr_bit, ctl, timeout_cnt,
					sem_addr, mmio_read_32(sem_addr));
			return -EBUSY;
		}

		mmio_write_32(sem_addr, BIT(ctl_bit));
		udelay(1);
	}

end:
	VERBOSE("%s sem_addr = 0x%x usr_bit:%d ctl:%d (sem_addr(0x%08x) = 0x%08x)(%u)\n",
		__func__, sem_addr, usr_bit, ctl, sem_addr,
		mmio_read_32(sem_addr), timeout_cnt);

	return 0;
}

int apusys_infra_dcm_setup(void)
{
	mmio_write_32(APU_REG_AO_GLUE_CONFG,
		      mmio_read_32(APU_REG_AO_GLUE_CONFG) | BIT(24) | BIT(26));

	return 0;
}
