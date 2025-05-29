#
# Copyright (c) 2024-2025, Texas Instruments Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

# We dont have system level coherency capability
USE_COHERENT_MEM	:=	0

DDR_16BIT	:= 1
$(eval $(call add_define,DDR_16BIT))

ifeq (${IMAGE_BL1}, 1)
override ENABLE_PIE := 0
endif

K3_SPL_IMG_OFFSET       :=      0x80000
$(eval $(call add_define,K3_SPL_IMG_OFFSET))

DTB_FILE_NAME ?= k3-am62l-ddr.dtb

$(eval $(call MAKE_LIB_DIRS))

include lib/libfdt/libfdt.mk

define add_tfcflag
	TF_CFLAGS_aarch64	+= -Wno-address-of-packed-member
endef

define add_asflag
	ASFLAGS 		+= -DBL1_DTB_PATH=\"${BUILD_PLAT}/fdts/$(DTB_FILE_NAME)\"
	ASFLAGS 		+= -DDTB_ARRAY_SIZE=9400
endef

define add_dtb
am62l_bl1: bl1 dtbs
	./${PLAT_PATH}/common/am62l-bl1-dtb.sh ${BUILD_PLAT}/bl1/bl1.elf ${BUILD_PLAT}/fdts/$(DTB_FILE_NAME) ${BUILD_PLAT}/bl1.bin

all: am62l_bl1
endef

$(eval $(call add_tfcflag))
$(eval $(call add_asflag))
$(eval $(call add_dtb))

FDT_SOURCES	:= fdts/$(patsubst %.dtb,%.dts,$(DTB_FILE_NAME)) \

PLAT_INCLUDES		+=	\
				-Idrivers/ti/k3-ddrss	\
				-Idrivers/ti/k3-ddrss/common	\
				-Idrivers/ti/k3-ddrss/16bit	\
				-Iinclude/lib/libfdt	\

K3_LPDDR4_SOURCES	+= 	\
				drivers/ti/k3-ddrss/am62l-ddrss.c \
				drivers/ti/k3-ddrss/lpddr4_obj_if.c \
				drivers/ti/k3-ddrss/lpddr4.c \
				drivers/ti/k3-ddrss/lpddr4_16bit_ctl_regs_rw_masks.c \
				drivers/ti/k3-ddrss/lpddr4_16bit.c \
				${PLAT_PATH}/common/am62l-ddr-dtb.S \


BL1_SOURCES		+=	\
				${PLAT_PATH}/common/am62l_bl1_setup.c	\
				plat/ti/common/k3_helpers.S	\
				${PLAT_PATH}/common/am62l_topology.c	\
				drivers/io/io_storage.c \
				${K3_LPDDR4_SOURCES}			\


BL32_BASE ?= 0x80200000
$(eval $(call add_define,BL32_BASE))

PRELOADED_BL33_BASE ?= 0x82000000
$(eval $(call add_define,PRELOADED_BL33_BASE))

K3_HW_CONFIG_BASE ?= 0x88000000
$(eval $(call add_define,K3_HW_CONFIG_BASE))
