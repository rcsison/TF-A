#
# Copyright (c) 2024, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

#Prologue, init variable
LOCAL_DIR := $(call GET_LOCAL_DIR)

#Define your module name
MODULE := smmu

#Add your source code here
LOCAL_SRCS-y := ${LOCAL_DIR}/smmu.c

ifeq ($(MTK_SOC), mt8196)
CFLAGS += -DMTK_SMMU_MT8196
endif

#Epilogue, build as module
$(eval $(call MAKE_MODULE,$(MODULE),$(LOCAL_SRCS-y),$(MTK_BL)))
