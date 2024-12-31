#
# Copyright (c) 2025, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

#Prologue, init variable
LOCAL_DIR := $(call GET_LOCAL_DIR)

#Define your module name
MODULE := mminfra

PLAT_INCLUDES += -I${MTK_PLAT}/include/drivers/

ifeq ($(MTKLIB_PATH),)
#Add your source code here
LOCAL_SRCS-y := ${LOCAL_DIR}/mminfra_stub.c
endif

#Epilogue, build as module
$(eval $(call MAKE_MODULE,$(MODULE),$(LOCAL_SRCS-y),$(MTK_BL)))

