#
# Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

ifndef common-platform-mk
        common-platform-mk := $(lastword $(MAKEFILE_LIST))

        include $(dir $(common-platform-mk))common-defaults.mk
        include $(dir $(common-platform-mk))utilities.mk

        platform-root-dir := $(dir $(common-platform-mk))../plat
        platform-makefiles := $(call rwildcard,$(platform-root-dir),platform.mk)

        platform-dirs := $(patsubst %/platform.mk,%,$(platform-makefiles))
        platform-dir := $(filter %/$(PLAT),$(platform-dirs))

        platform-list := $(notdir $(platform-dirs))

        ifeq ($(platform-dir),)
                $(error error: invalid platform specified - the following $\
                        platforms are available: $(platform-list))
        endif

        platform-mk := $(platform-dir)/platform.mk
        platform-defaults-mk := $(wildcard $(platform-dir)/platform_defaults.mk)
endif
