/*
 * Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <plat/arm/common/plat_arm.h>
#include <platform_def.h>

static struct transfer_list_header *secure_tl = NULL;

#if CRYPTO_SUPPORT
#if defined(IMAGE_BL1) || RESET_TO_BL2 || defined(IMAGE_BL31)
static unsigned char heap[TF_MBEDTLS_HEAP_SIZE];

#define MBEDTLS_HEAP_ADDR heap
#define MBEDTLS_HEAP_SIZE sizeof(heap)
#else
static struct crypto_heap_info heap_info;

#define MBEDTLS_HEAP_ADDR heap_info.addr
#define MBEDTLS_HEAP_SIZE heap_info.size

struct transfer_list_entry *
arm_transfer_list_set_heap_info(struct transfer_list_header *tl)
{
	struct transfer_list_entry *te =
		transfer_list_find(tl, TL_TAG_MBEDTLS_HEAP_INFO);
	assert(te != NULL);

	heap_info = *(struct crypto_heap_info *)transfer_list_entry_data(te);
	return te;
}
#endif /* defined(IMAGE_BL1) || RESET_TO_BL2 || defined(IMAGE_BL31) */

int __init arm_get_mbedtls_heap(void **heap_addr, size_t *heap_size)
{
	assert(heap_addr != NULL);
	assert(heap_size != NULL);
	*heap_addr = MBEDTLS_HEAP_ADDR;
	*heap_size = MBEDTLS_HEAP_SIZE;

	return 0;
}
#endif /* CRYPTO_SUPPORT */

void arm_transfer_list_dyn_cfg_init(struct transfer_list_header *tl)
{
	struct transfer_list_entry *te;
	bl_mem_params_node_t *next_param_node =
		get_bl_mem_params_node(HW_CONFIG_ID);
	assert(next_param_node != NULL);

	/*
	 * The HW_CONFIG needs to be authenticated via the normal loading
	 * mechanism. Pre-allocate a TE for the configuration and update the
	 * load information so the configuration is loaded directly into the TE.
	 */
	te = transfer_list_add(tl, TL_TAG_FDT, PLAT_ARM_HW_CONFIG_SIZE, NULL);
	assert(te != NULL);

	next_param_node->image_info.h.attr &= ~IMAGE_ATTRIB_SKIP_LOADING;
	next_param_node->image_info.image_max_size = PLAT_ARM_HW_CONFIG_SIZE;
	next_param_node->image_info.image_base =
		(uintptr_t)transfer_list_entry_data(te);
}

void arm_transfer_list_populate_ep_info(bl_mem_params_node_t *next_param_node,
					struct transfer_list_header *tl)
{
	uint32_t next_exe_img_id;
	entry_point_info_t *ep;
	struct transfer_list_entry *te;

	assert(next_param_node != NULL);

	while ((next_exe_img_id = next_param_node->next_handoff_image_id) !=
	       INVALID_IMAGE_ID) {
		next_param_node =
			&bl_mem_params_desc_ptr[get_bl_params_node_index(
				next_exe_img_id)];
		assert(next_param_node != NULL);

		te = transfer_list_add(tl, TL_TAG_EXEC_EP_INFO64,
				       sizeof(entry_point_info_t),
				       &next_param_node->ep_info);
		assert(te != NULL);

		ep = transfer_list_entry_data(te);

		if ((next_exe_img_id == BL32_IMAGE_ID) && SPMC_AT_EL3) {
			/*
			 * Populate the BL32 image base, size and max limit in
			 * the entry point information, since there is no
			 * platform function to retrieve them in generic
			 * code. We choose arg2, arg3 and arg4 since the generic
			 * code uses arg1 for stashing the SP manifest size. The
			 * SPMC setup uses these arguments to update SP manifest
			 * with actual SP's base address and it size.
			 */
			ep->args.arg2 = next_param_node->image_info.image_base;
			ep->args.arg3 = next_param_node->image_info.image_size;
			ep->args.arg4 =
				next_param_node->image_info.image_base +
				next_param_node->image_info.image_max_size;
		}

		next_exe_img_id = next_param_node->next_handoff_image_id;
	}

	flush_dcache_range((uintptr_t)tl, tl->size);
}

int arm_transfer_list_mboot_init(uint8_t **event_log, size_t *max_size)
{
	struct transfer_list_entry *te;

#if defined(IMAGE_BL1)
	te = transfer_list_add(secure_tl, TL_TAG_XFERLIST_EVLOG, 0x200, NULL);

	if (te == NULL) {
		INFO("Failed to find add event log entry into TL!\n");
		return -1;
	}

	/*
	 * The event log starts 4 bytes from the beginning of the entry data, these
	 * bytes are reserved as a flags field.
	 */
	*event_log = (uint8_t *)transfer_list_entry_data(te) + 4;
	*max_size = te->data_size - 4;
#else
	/*
	 * BL1 and BL2 utilize a shared event log. Prior to transferring control,
	 * BL1 adjusts the size of this entry to precisely match the event log's
	 * contents.
	 */
	te = transfer_list_find(secure_tl, TL_TAG_XFERLIST_EVLOG);

	if (te == NULL) {
		WARN("Unable to find event log in secure TL.\n");
		return -1;
	}

	size_t prev_size = te->data_size;

	if (transfer_list_set_data_size(secure_tl, te,
					PLAT_ARM_EVENT_LOG_MAX_SIZE)) {
		*event_log =
			(uint8_t *)transfer_list_entry_data(te) + prev_size;
		*max_size = te->data_size;
	} else {
		struct transfer_list_entry *new_te =
			transfer_list_add(secure_tl, TL_TAG_XFERLIST_EVLOG,
					  PLAT_ARM_EVENT_LOG_MAX_SIZE,
					  transfer_list_entry_data(te));

		if (new_te == NULL) {
			INFO("Failed to find add event log entry into TL!\n");
			return -1;
		}

		transfer_list_rem(secure_tl, te);

		*event_log =
			(uint8_t *)transfer_list_entry_data(new_te) + prev_size;
		*max_size = new_te->data_size;
	};
#endif
	return 0;
}

int arm_transfer_list_mboot_finish(size_t cursor)
{
	/*
	 * Resize the TE to exactly the size of the event log to allow BL2 to know
	 * where to continue extending it from.
	 */
	struct transfer_list_entry *te =
		transfer_list_find(secure_tl, TL_TAG_XFERLIST_EVLOG);

	if (transfer_list_set_data_size(secure_tl, te, cursor)) {
		WARN("Unable to resize event log TE.\n");
		return -1;
	}

	return 0;
}

struct transfer_list_header *arm_transfer_list_init(void *addr, size_t size)
{
	struct transfer_list_header *tl = NULL;

	if (transfer_list_check_header(addr) == TL_OPS_ALL) {
		INFO("Transfer list already initialised at %p.\n", addr);
		return addr;
	}

	tl = transfer_list_init((void *)addr, size);
	assert(tl != NULL);

	if (tl == NULL) {
		ERROR("Failed to initialise TL at %p with size %lu!\n", addr,
		      size);
		panic();
	}

	return tl;
}

struct transfer_list_header *arm_secure_transfer_list_init(void *addr,
							   size_t size)
{
	return secure_tl = transfer_list_init((void *)addr, size);
}
