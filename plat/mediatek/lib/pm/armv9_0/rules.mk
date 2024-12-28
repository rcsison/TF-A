#
# Copyright (c) 2024, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

#Prologue, init variable
LOCAL_DIR := $(call GET_LOCAL_DIR)

#Define your module name
MODULE := armv${CONFIG_MTK_PM_ARCH}

#Add your source code here
LOCAL_SRCS-y := ${LOCAL_DIR}/pwr_ctrl.c

#Epilogue, build sources, since needs IMAGE_AT_EL3
$(eval $(call MAKE_MODULE,$(MODULE),$(LOCAL_SRCS-y),$(MTK_BL)))
