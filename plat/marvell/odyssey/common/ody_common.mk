# Copyright (c) 2022 Marvell.
#
# SPDX-License-Identifier:     BSD-3-Clause
# https://spdx.org/licenses

WARNINGS		+=	-Wno-implicit-function-declaration
TF_CFLAGS_aarch64	+=	-mno-outline-atomics

BL2_AT_EL3		:=	1

# System coherency is managed in hardware
HW_ASSISTED_COHERENCY	:=	1

# Demeter (neoverse_v2) core support
CTX_INCLUDE_AARCH32_REGS	:=	0

# When building for systems with hardware-assisted coherency, there's no need to
# use USE_COHERENT_MEM. Require that USE_COHERENT_MEM must be set to 0 too.
USE_COHERENT_MEM	:=	0

# Some systems may have External LLC, core needs to be made aware
NEOVERSE_Vx_EXTERNAL_LLC :=    1

# GIC related macros
# Enable GIC v4 extension
GIC_ENABLE_V4_EXTN	:=	1
GICV3_SUPPORT_GIC600	:=	1

# Enable MPAM for Linux
ENABLE_MPAM_FOR_LOWER_ELS	:=	1

# Enable Activity Monitor Unit extensions
ENABLE_FEAT_AMU		:= 	1
ENABLE_AMU_AUXILIARY_COUNTERS	:= 0

ENABLE_3438991		:=	1
$(eval $(call add_define,ENABLE_3438991))

ENABLE_3696445		:=	1
$(eval $(call add_define,ENABLE_3696445))
# Enable NonSecure access for Coresight's ETE and TRBE blocks
ENABLE_TRBE_FOR_NS		:= 1
ENABLE_SYS_REG_TRACE_FOR_NS	:= 1
ENABLE_TRF_FOR_NS		:= 1

# Handle EA in the current exception level
HANDLE_EA_EL3_FIRST	:=	0

# RAS extn (disable for now)
ENABLE_FEAT_RAS 	:=	0

RESET_TO_BL2            :=      1
ENABLE_FEAT_FGT         :=      0

PLAT_XLAT_TABLES_DYNAMIC := 1
$(eval $(call add_define,PLAT_XLAT_TABLES_DYNAMIC))

ifneq ($(BUILD_UEFI),)
$(eval $(call add_define,BUILD_UEFI))
endif

ifeq (${BUILD_TYPE}, release)
	# Use LOG_LEVEL_WARN in release builds
        LOG_LEVEL	:=	50
endif

# enable Marvel ATF Runtime Logging
USE_MRVL_TF_LOGGING	:=	0

ODY_PLAT_BASE	:= plat/marvell/odyssey
ODY_PLAT_INCLUDE_BASE	:= include/plat/marvell/odyssey
ODY_PLAT_CSR_INCLUDE	:= $(ODY_PLAT_INCLUDE_BASE)/csr
ODY_PLAT_DRV_INCLUDE	:= include/drivers/marvell/odyssey

# Enable workarounds for selected neoverse-v2 erratas.
ERRATA_V2_2779511	:= 1
ERRATA_V2_2855383	:= 1
ERRATA_V2_2813404	:= 1
ERRATA_V2_2743011	:= 1
WORKAROUND_CVE_2022_23960 := 1
ERRATA_V2_3604871	:= 1
ERRATA_V2_3442699	:= 1
ERRATA_V2_3099206	:= 0

include lib/xlat_tables_v2/xlat_tables.mk
include drivers/arm/gic/v3/gicv3.mk
include lib/libfdt/libfdt.mk

PLAT_INCLUDES		+=	-I$(ODY_PLAT_INCLUDE_BASE)/common	\
				-I$(ODY_PLAT_INCLUDE_BASE)/common/aarch64 \
				-I$(ODY_PLAT_BASE)/common/include \
				-I$(ODY_PLAT_CSR_INCLUDE) \
 				-I$(ODY_PLAT_DRV_INCLUDE) \
				-Iinclude/arch/aarch64	\
				-Iinclude/common \
				-Iinclude/lib \
				-Iinclude/lib/libfdt \
				-Iinclude

PLAT_BL_COMMON_SOURCES	+=	${XLAT_TABLES_LIB_SRCS} \
				$(ODY_PLAT_BASE)/common/ody_common.c	\
				$(ODY_PLAT_BASE)/common/ody_console.c	\
				$(ODY_PLAT_INCLUDE_BASE)/common/aarch64/ody_macros.S \
				$(ODY_PLAT_BASE)/common/aarch64/plat_helpers.S	\
				$(ODY_PLAT_BASE)/common/ody_io_storage.c	\
				$(ODY_PLAT_BASE)/common/ody_image_load.c	\
				$(ODY_PLAT_BASE)/common/ody_security.c \
				$(ODY_PLAT_BASE)/common/ody_setup.c \
				$(ODY_PLAT_BASE)/common/plat_dram.c \
				$(ODY_PLAT_BASE)/common/ody_mmap_utils.c \
				$(ODY_PLAT_BASE)/common/dlmalloc.c \
				$(ODY_PLAT_BASE)/common/plat_mem_alloc.c \
				$(ODY_PLAT_BASE)/common/ody_gpio.c \
				drivers/marvell/odyssey/ody_xcp.c \
				drivers/marvell/odyssey/ody_timers.c \
				drivers/delay_timer/delay_timer.c \
				lib/cpus/aarch64/neoverse_v2.S	\
				drivers/arm/pl011/aarch64/pl011_console.S

BL2_SOURCES		+=	$(ODY_PLAT_BASE)/common/ody_bl2_setup.c \
				$(ODY_PLAT_BASE)/common/ody_delay_timer.c \
				$(ODY_PLAT_BASE)/common/ody_ecam.c \
				$(ODY_PLAT_BASE)/common/ody_iobn.c \
				$(ODY_PLAT_BASE)/common/ody_ecam_ops.c \
				$(ODY_PLAT_BASE)/common/plat_board_cfg.c \
				$(ODY_PLAT_BASE)/common/ody_i3c_file.c \
				$(ODY_PLAT_BASE)/common/aarch64/ody_bl2_mem_params_desc.c \
				$(ODY_PLAT_BASE)/common/aarch64/ody_reset_handler.S \
				drivers/io/io_storage.c \
				lib/timers/timers.c \
				common/desc_image_load.c

BL31_SOURCES		+=	$(ODY_PLAT_BASE)/common/ody_bl31_setup.c \
				$(ODY_PLAT_BASE)/common/ody_delay_timer.c \
				$(ODY_PLAT_BASE)/common/ody_gicv3.c \
				$(ODY_PLAT_BASE)/common/plat_topology.c \
				$(ODY_PLAT_BASE)/common/ody_svc.c \
				$(ODY_PLAT_BASE)/common/ody_legacy_pm.c \
				$(ODY_PLAT_BASE)/common/ody_pwrc.c \
				plat/common/plat_psci_common.c \
				plat/common/plat_gicv3.c \
				plat/marvell/odyssey/common/ody_ehf.c \
				drivers/arm/gic/v3/gic-x00.c \
				${GICV3_SOURCES} \
				lib/timers/timers.c \
				drivers/marvell/odyssey/gti_watchdog.c

PROGRAMMABLE_RESET_ADDRESS	:=	1
PL011_GENERIC_UART	:=	1
EL3_EXCEPTION_HANDLING	:=	1
ASM_ASSERTION		:=	1
CRASH_REPORTING		:=	1

WORKAROUND_CVE_2017_5715	:=	1

ifeq (${USE_MRVL_TF_LOGGING},1)
DEF_LOG_MODULES ?= DUMMY_bl?_common_drivers_lib_plat_services
MRVL_ODY_DEBUG_H ?= ody_debug.h
# MRVL_TF_LOG_DEF constructs cmd-line options for ATF Runtime Logging feature
#
#   $(1) = source file (%.c)
#   $(2) = BL stage (2, 2u, 30, 31, 32, 33)
define MRVL_TF_LOG_DEF
$(eval LOG_MODULES := $(subst ?,$(2),$(DEF_LOG_MODULES)))
$(eval SRC_MOD := $(subst ..//,,$(1)))
$(eval LOG_MOD := $(word 1,$(subst /, ,$(SRC_MOD))))
$(eval $(if $(findstring $(LOG_MOD),$(LOG_MODULES)),,$(error "Unknown logging module '$(LOG_MOD)' ($(1)) (missing from $(LOG_MODULES))")))
$(eval LOG_MOD_SPLIT_LIST := $(firstword $(subst $(LOG_MOD), ,$(LOG_MODULES))))
$(eval LOG_MOD_INDEX := $(shell echo $$(($(words $(subst _, ,$(LOG_MOD_SPLIT_LIST)))-1))))
$(eval LOG_MOD_MASK := $(shell echo $(LOG_MOD_INDEX) | awk '{ print (2 ^ $$1); }'))
$(eval MRVL_TF_LOGGING := -DMRVL_TF_LOG_MODULE=$(LOG_MOD_MASK) -include $(MRVL_ODY_DEBUG_H))
endef
endif
