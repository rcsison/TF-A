/*
 * Copyright (c) 2022 Marvell.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 * https://spdx.org/licenses
 */

#include <debug.h>
#include <lib/psci/psci.h>
#include <runtime_svc.h>
#include <ody-arch.h>
#include <ody_svc.h>
#include <stdint.h>
#include <tools_share/uuid.h>
#include <string.h>
#include <plat_ody.h>
#include <errno.h>
#include <libfdt.h>
#include <plat_dram.h>
#include <platform_svc.h>

#define debug_svc(x, ...)
/*
 * FIXME: UUID should be different for platforms with different set
 *        of SMC calls.
 */
/* OEM Service UUID */
DEFINE_SVC_UUID2(ody_svc_uid,
		0x6baa15e7, 0x95b9, 0x480e, 0xa0, 0x22,
		0x13, 0x8a, 0xa4, 0xee, 0x37, 0xa8);

/* Setup Standard Services */
static int32_t ody_svc_setup(void)
{
	return 0;
}
extern void bl31_set_ap_boot_stat(uint64_t val);

WEAK uintptr_t plat_ody_svc_smc_handler(uint32_t smc_fid,
					u_register_t x1,
					u_register_t x2,
					u_register_t x3,
					u_register_t x4,
					void *cookie,
					void *handle,
					u_register_t flags)
{
	debug_svc("Unimplemented Odyssey Service Call: 0x%x\n", smc_fid);
	SMC_RET1(handle, SMC_UNK);
}

/*
 * Top-level OEM Service SMC handler
 */
uintptr_t ody_svc_smc_handler(uint32_t smc_fid,
				 u_register_t x1,
				 u_register_t x2,
				 u_register_t x3,
				 u_register_t x4,
				 void *cookie,
				 void *handle,
				 u_register_t flags)
{
	int64_t ret = 0;

	debug_svc("Odyssey Service Call: 0x%x Args:0x%lx 0x%lx 0x%lx 0x%lx\n",
			smc_fid, x1, x2, x3, x3);

	switch (smc_fid) {
	case ODY_SVC_CALL_COUNT:
		/*
		 * Return the number of Service Calls.
		 */
		SMC_RET1(handle,
			ODY_NUM_CALLS + PLAT_ODY_NUM_SMC_CALLS);
		break;

	case ODY_SVC_UID:
		/* Return UID to the caller */
		SMC_UUID_RET(handle, ody_svc_uid);

	case ODY_SVC_VERSION:
		/* Return the version of current implementation */
		SMC_RET2(handle, PLAT_ODY_VERSION_MAJOR,
			PLAT_ODY_VERSION_MINOR);
		break;

	case ODY_DRAM_SIZE:
		/* Current implementation support only one node */
		if (x1 >= 1) {
			ret = 0;
			SMC_RET1(handle, ret);
		}
		ret = ody_dram_size();
		SMC_RET1(handle, ret);
		break;

	default:
		return plat_ody_svc_smc_handler(smc_fid, x1, x2, x3, x4,
			cookie, handle, flags);
	}
}

/* Register Standard Service Calls as runtime service */
DECLARE_RT_SVC(
		ody_svc,
		OEN_SIP_START,
		OEN_SIP_END,
		SMC_TYPE_FAST,
		ody_svc_setup,
		ody_svc_smc_handler
);
