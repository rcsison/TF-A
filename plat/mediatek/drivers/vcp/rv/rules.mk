#
# Copyright (c) 2024, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

#Prologue, init variable
LOCAL_DIR := $(call GET_LOCAL_DIR)

#Define your module name
MODULE := vcp_rv_${MTK_SOC}

PLAT_INCLUDES += -I${MTK_PLAT}/drivers/vcp/${MTK_SOC}
$(eval $(call add_defined_option,CONFIG_MTK_TINYSYS_MMUP_SUPPORT))

#Add your source code here

LOCAL_SRCS-${CONFIG_MTK_TINYSYS_VCP} := ${LOCAL_DIR}/vcp_common.c
LOCAL_SRCS-${CONFIG_MTK_TINYSYS_MMUP} += ${LOCAL_DIR}/mmup_common.c

#Epilogue, build as module
$(eval $(call MAKE_MODULE,$(MODULE),$(LOCAL_SRCS-y),$(MTK_BL)))
