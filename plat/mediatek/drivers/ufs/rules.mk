#
# Copyright (c) 2025, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

ifeq ($(MTKLIB_PATH),)
LOCAL_DIR := $(call GET_LOCAL_DIR)

MODULE := ufs

LOCAL_SRCS-y := $(LOCAL_DIR)/ufs_ctrl.c

PLAT_INCLUDES += -I$(LOCAL_DIR)
PLAT_INCLUDES += -I$(MTK_PLAT)/include/drivers/

ifeq ($(wildcard $(MTK_PLAT)/priv/ufs/),)
LOCAL_SRCS-y := $(LOCAL_DIR)/ufs_stub.c
endif

$(eval $(call MAKE_MODULE,$(MODULE),$(LOCAL_SRCS-y),$(MTK_BL)))
endif
