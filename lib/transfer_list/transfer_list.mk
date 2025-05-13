#
# Copyright (c) 2023-2025, Arm Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

LIBTL_DIR	:= $(BUILD_PLAT)/lib
LIBTL_NAME	:= tl

INCLUDES	+= -I$(LIBTL_PATH)/include -I$(LIBTL_PATH)/include/arm

LIBTL_SRCS	:= $(addprefix ${LIBTL_PATH}/src/,	\
			arm/ep_info.c			\
			generic/logging.c		\
			generic/transfer_list.c		\
)

$(eval $(call MAKE_LIB,tl))
