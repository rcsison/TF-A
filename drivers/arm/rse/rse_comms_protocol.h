/*
 * Copyright (c) 2022, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __RSE_COMMS_PROTOCOL_H__
#define __RSE_COMMS_PROTOCOL_H__

#include <cdefs.h>
#include <stdint.h>

#include <psa/client.h>
#include "rse_comms_protocol_embed.h"
#include "rse_comms_protocol_pointer_access.h"

#define RSE_COMMS_PROTOCOL_VERSION (0b10)

enum rse_comms_protocol_version_t {
	RSE_COMMS_PROTOCOL_EMBED = 0,
	RSE_COMMS_PROTOCOL_POINTER_ACCESS = 1,
};

enum rse_comms_packet_type_t {
	RSE_COMMS_PACKET_TYPE_MSG_NEEDS_REPLY      = 0b00,
	RSE_COMMS_PACKET_TYPE_MSG_NO_REPLY         = 0b01,
	RSE_COMMS_PACKET_TYPE_REPLY                = 0b10,
	RSE_COMMS_PACKET_TYPE_PROTOCOL_ERROR_REPLY = 0b11,
};

#define METADATA_PACKET_TYPE_OFFSET         (6)
#define METADATA_PACKET_TYPE_MASK           (0b11)
#define METADATA_USES_CRYPTOGRAPHY_OFFSET   (5)
#define METADATA_USES_CRYPTOGRAPHY_MASK     (0b1)
#define METADATA_USES_ID_EXTENSION_OFFSET   (4)
#define METADATA_USES_ID_EXTENSION_MASK     (0b1)
#define METADATA_PROTOCOL_VERSION_OFFSET    (0)
#define METADATA_PROTOCOL_VERSION_MASK      (0b111)

#define GET_METADATA_FIELD(_field, _metadata) \
	(((_metadata) >> METADATA_ ## _field ## _OFFSET) & (METADATA_ ## _field ## _MASK))
#define SET_METADATA_FIELD(_field, _value) \
	(((_value) & METADATA_ ## _field ## _MASK) << (METADATA_ ## _field ## _OFFSET))
#define SET_ALL_METADATA_FIELDS(_packet_type, _uses_crypto, _uses_id, _protocol_version) \
	(SET_METADATA_FIELD(PACKET_TYPE, (_packet_type)) | \
	 SET_METADATA_FIELD(USES_CRYPTOGRAPHY, (_uses_crypto)) | \
	 SET_METADATA_FIELD(USES_ID_EXTENSION, (_uses_id)) | \
	 SET_METADATA_FIELD(PROTOCOL_VERSION, (_protocol_version)))

struct __packed serialized_rse_comms_header_t {
	uint8_t metadata;
	uint8_t sender_id;
	uint8_t receiver_id;
	uint8_t seq_num;
	uint16_t client_id;
	uint16_t application_id;
	uint8_t protocol_ver;
	/* Pad out to 4 byte alignment */
	uint8_t __reserved[3];
};

/* MHU message passed from Host to RSE to deliver a PSA client call */
struct __packed serialized_rse_comms_msg_t {
	struct serialized_rse_comms_header_t header;
	union __packed {
		struct rse_embed_msg_t embed;
		struct rse_pointer_access_msg_t pointer_access;
	} msg;
};

/* MHU reply message to hold the PSA client reply result returned by RSE */
struct __packed serialized_rse_comms_reply_t {
	struct serialized_rse_comms_header_t header;
	union __packed {
		struct rse_embed_reply_t embed;
		struct rse_pointer_access_reply_t pointer_access;
	} reply;
};

/* in_len and out_len are uint8_ts, therefore if there are more than 255 iovecs
 * an error may occur.
 */
CASSERT(PSA_MAX_IOVEC <= UINT8_MAX, assert_rse_comms_max_iovec_too_large);

psa_status_t rse_protocol_serialize_msg(psa_handle_t handle,
					int16_t type,
					const psa_invec *in_vec,
					uint8_t in_len,
					const psa_outvec *out_vec,
					uint8_t out_len,
					struct serialized_rse_comms_msg_t *msg,
					size_t *msg_len);

psa_status_t rse_protocol_deserialize_reply(psa_outvec *out_vec,
					    uint8_t out_len,
					    psa_status_t *return_val,
					    const struct serialized_rse_comms_reply_t *reply,
					    size_t reply_size);

#endif /* __RSE_COMMS_PROTOCOL_H__ */
