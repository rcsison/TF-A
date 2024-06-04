/*
 * Copyright (c) 2024, NVIDIA Corporation. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <string.h>

#include <plat/common/platform.h>
#include <services/rmm_el3_token_sign.h>

static struct el3_token_sign_request el3_req = { 0 };
static bool el3_req_valid;

/*
 * FVP does not support HES, so provide 0's as keys.
 */
int plat_rmmd_el3_token_sign_get_rak_pub(uintptr_t buf, size_t *len,
					 unsigned int type)
{
	(void)type;
	if (*len < 97U) {
		return E_RMM_INVAL;
	}

	if (type != ATTEST_KEY_CURVE_ECC_SECP384R1) {
		ERROR("Invalid ECC curve specified\n");
		return E_RMM_INVAL;
	}

	/*
	 * According to https://www.secg.org/sec1-v2.pdf 2.3.3
	 * the size of the ECDSA P384 public key is 97 bytes.
	 */
	*len = 97U;

	/* TODO: Provide real public key */
	(void)memset((void *)buf, 0, *len);

	return 0;
}

int plat_rmmd_el3_token_sign_push_req(const struct el3_token_sign_request *req)
{
	/*
	 * TODO: Today this function is called with a lock held on the
	 * RMM<->EL3 shared buffer. In the future, we may move to a
	 * different design that may require handling multi-threaded
	 * calls to this function, for example, if we have a per CPU
	 * buffer between RMM and EL3.
	 */
	if (el3_req_valid) {
		return E_RMM_AGAIN;
	}

	el3_req = *req;

	if (el3_req.hash_alg_id != EL3_TOKEN_SIGN_HASH_ALG_SHA384 ||
	    el3_req.sig_alg_id != ATTEST_KEY_CURVE_ECC_SECP384R1) {
		return E_RMM_INVAL;
	}

	el3_req_valid = true;

	return 0;
}

int plat_rmmd_el3_token_sign_pull_resp(struct el3_token_sign_response *resp)
{
	if (el3_req_valid == false) {
		return E_RMM_AGAIN;
	}

	resp->rec_granule = el3_req.rec_granule;
	resp->req_ticket = el3_req.req_ticket;
	resp->sig_len = (uint16_t)sizeof(resp->signature_buf);
	/* TODO: Provide real signature */
	memset(resp->signature_buf, 0, sizeof(resp->signature_buf));

	el3_req_valid = false;

	return 0;
}
