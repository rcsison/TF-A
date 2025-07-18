#
# Copyright (c) 2025, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

#Prologue, init variable
LOCAL_DIR := $(call GET_LOCAL_DIR)

#Define your module name
MODULE := thermal_${MTK_SOC}

#Add your source code here
LOCAL_SRCS-y := ${LOCAL_DIR}/soc_temp_lvts.c
LOCAL_SRCS-y += ${LOCAL_DIR}/../src/thermal_lvts.c

#Epilogue, build as module
$(eval $(call MAKE_MODULE,$(MODULE),$(LOCAL_SRCS-y),$(MTK_BL)))
