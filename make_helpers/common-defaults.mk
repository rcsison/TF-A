#
# Copyright (c) 2025, Arm Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

ifndef common-defaults-mk
        common-defaults-mk := $(lastword $(MAKEFILE_LIST))

        # The platform to build for.
        PLAT := fvp
endif
