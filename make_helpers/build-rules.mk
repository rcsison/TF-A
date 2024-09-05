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
        # Force a target to be rebuilt when a value changes.
        #
        # Parameters:
        #
        #   - $1: The target to rebuild upon change of value.
        #   - $2: The value to watch.
        #
        # Make does not track changes to the recipe of a rule, only whether the
        # file it generates is out of date with regard to its dependencies. This
        # can mean that a target may not be rebuilt even when flags which modify
        # how it is built change, leading to inconsistent build artefacts.
        #
        # This function resolves this problem by hashing a value - usually the
        # command used to build the target - and checking it against the hash
        # stored by previous builds of the target. The rule is then forced to
        # re-run whenever the current hash does not match the hash from the
        # previous build.
        #

        define build-rule-hash
                $1-hash-cmd := $2

                $1-hash-old := $$(file <$1.hash)
                $1-hash-new := $$(call sha256,$$($1-hash-cmd))

                $1-hash-fresh := $$(filter $$($1-hash-new),$$($1-hash-old))
                $1-hash-force := $$(if $$($1-hash-fresh),,FORCE)

                $1: $1.hash
                $1.hash: $$($1-hash-force) | $$$$(@D)/
			$$(file >$1.hash,$$($1-hash-new))
        endef

        %/:
		$(s)echo '  MD      '$(call escape-shell,$(abspath $@))
		$(q)mkdir -p $(call escape-shell,$@)

        .PHONY: FORCE
        FORCE: ;
endif
