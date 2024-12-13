# Copyright (c) 2022 Marvell.
#
# SPDX-License-Identifier:     BSD-3-Clause
# https://spdx.org/licenses

include plat/marvell/odyssey/common/ody_common.mk

PLAT_INCLUDES += -Iplat/marvell/odyssey/ody/include

PLAT_BL_COMMON_SOURCES	+= plat/marvell/odyssey/ody/plat_setup.c
