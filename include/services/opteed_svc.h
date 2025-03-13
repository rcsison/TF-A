#ifndef _OPTEED_SVC_H
#define _OPTEED_SVC_H

#include <stdint.h>
#include <common/debug.h>

#if defined(SPD_opteed)
/**
 * opteed_smc_handler - pass an SMC call down to OP-TEE for handling.
 *
 * @smc_fid: SMC function ID
 * @x1: SMC parameter 1
 * @x2: SMC parameter 2
 * @x3: SMC parameter 3
 * @x4: SMC parameter 4
 * @cookie: contect data
 * @handle: handle to the current secure state
 * @flags: SMC flags
 */
uintptr_t opteed_smc_handler(uint32_t smc_fid,
			 u_register_t x1,
			 u_register_t x2,
			 u_register_t x3,
			 u_register_t x4,
			 void *cookie,
			 void *handle,
			 u_register_t flags);
#else
static inline uintptr_t opteed_smc_handler(uint32_t smc_fid,
			 u_register_t x1,
			 u_register_t x2,
			 u_register_t x3,
			 u_register_t x4,
			 void *cookie,
			 void *handle,
			 u_register_t flags)
{
	panic("%s: OP-TEE support not enabled", __func__);
}
#endif


#endif /* _OPTEED_SVC_H */