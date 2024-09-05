#
# Copyright (c) 2024, Arm Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

ifndef build-rules-mk
        build-rules-mk := $(lastword $(MAKEFILE_LIST))

        include $(dir $(build-rules-mk))common.mk
        include $(dir $(build-rules-mk))utilities.mk

        .SECONDEXPANSION:
        .SUFFIXES:

        #
        # Create a target based on an arbitrary value.
        #
        # Parameters:
        #
        #   - $1: Path to the file that stores the hash of the value.
        #   - $2: Value to hash and to compare the old value against.
        #
        # This function creates a target which can be used as a dependency in
        # order to enable another target to depend on an arbitrary value,
        # ensuring that it is forcibly rebuilt when the value changes.
        #
        # This is primarily useful when the rebuild of a target depends on some
        # external or computed value that cannot directly be represented as a
        # standard file dependency.
        #
        # For instance, it can be used to force a rebuild when a configuration
        # parameter, version number, or any other non-file input changes.
        #

        define build-rule-hash
                $1-hash-old := $(file <$1)
                $1-hash-new  := $(call sha256,$2)

                $1-hash-fresh := $$(filter $$($1-hash-old),$$($1-hash-new))
                $1-hash-force := $$(if $$($1-hash-fresh),,FORCE)

                $1: $$($1-hash-force) | $$$$(@D)/
			$$(file >$1,$$($1-hash-new))
        endef

        %/:
		$(s)echo '  MD      '$(call escape-shell,$(abspath $@))
		$(q)mkdir -p $(call escape-shell,$@)

        .PHONY: FORCE
        FORCE: ;
endif
