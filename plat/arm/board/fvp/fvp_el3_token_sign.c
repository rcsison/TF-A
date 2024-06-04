/*
 * Copyright (c) 2024, NVIDIA Corporation. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <errno.h>
#include <string.h>

#include <plat/common/platform.h>
#include <services/rmmd_svc.h>

/*
 * Defines member of structure and reserves space
 * for the next member with specified offset.
 */
/* cppcheck-suppress [misra-c2012-20.7] */
#define SET_MEMBER(member, start, end)	\
	union {				\
		member;			\
		unsigned char reserved##end[((end) - (start))];	\
	}

#define EL3_TOKEN_RESPONSE_MAX_SIG_LEN 512

struct el3_token_sign_request {
	SET_MEMBER(uint32_t sig_alg_id, 0x0, 0x8);
	SET_MEMBER(uint64_t rec_granule, 0x8, 0x10);
	SET_MEMBER(uint64_t req_ticket, 0x10, 0x18);
	SET_MEMBER(uint32_t hash_alg_id, 0x18, 0x20);
	SET_MEMBER(uint8_t hash_buf[SHA512_DIGEST_SIZE], 0x20, 0x60);
};

struct el3_token_sign_response {
	SET_MEMBER(uint64_t rec_granule, 0x0, 0x8);
	SET_MEMBER(uint64_t req_ticket, 0x8, 0x10);
	SET_MEMBER(uint16_t sig_len, 0x10, 0x12);
	SET_MEMBER(uint8_t signature_buf[EL3_TOKEN_RESPONSE_MAX_SIG_LEN], 0x12, 0x212);
};

static struct el3_token_sign_request el3_req = { 0 };
static bool el3_req_valid;

/*
 * FVP does not support HES, so provide 0's as keys.
 */
int plat_rmmd_el3_token_sign_get_rak_pub(uintptr_t buf, size_t *len,
					 unsigned int type)
{
	(void)type;
	if (*len < 97) {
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
	*len = 97;

	/* TODO: Provide real public key */
	(void)memset((void *)buf, 0, *len);

	return 0;
}

int plat_rmmd_el3_token_sign_push_req(uint64_t buf_pa, uint64_t buf_size)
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

	if (buf_size < sizeof(struct el3_token_sign_request)) {
		return E_RMM_INVAL;
	}

	el3_req = *(struct el3_token_sign_request *)buf_pa;

	if (el3_req.hash_alg_id != EL3_TOKEN_SIGN_HASH_ALG_SHA384 ||
	    el3_req.sig_alg_id != ATTEST_KEY_CURVE_ECC_SECP384R1) {
		return E_RMM_INVAL;
	}

	el3_req_valid = true;

	return 0;
}

int plat_rmmd_el3_token_sign_pull_resp(uint64_t buf_pa, uint64_t *buf_size)
{
	struct el3_token_sign_response *resp =
		(struct el3_token_sign_response *)buf_pa;

	if (el3_req_valid == false) {
		return E_RMM_AGAIN;
	}

	if ((*buf_size == 0) ||
	    (*buf_size > sizeof(struct el3_token_sign_response))) {
		return E_RMM_INVAL;
	}

	resp->rec_granule = el3_req.rec_granule;
	resp->req_ticket = el3_req.req_ticket;
	resp->sig_len = *buf_size;
	/* TODO: Provide real signature */
	memset(resp->signature_buf, 0, resp->sig_len);

	el3_req_valid = false;

	return 0;
}
