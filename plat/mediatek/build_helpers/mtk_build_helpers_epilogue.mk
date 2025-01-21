#
# Copyright (c) 2022, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

# Include modules
MTK_USE_LIB_MODULE :=
$(eval $(call INCLUDE_MODULES,$(MODULES-y)))

# Include modules for MTK lib
MTK_USE_LIB_MODULE := 1
$(eval $(call INCLUDE_MODULES,$(LIB_MODULES-y)))
MTK_USE_LIB_MODULE :=

MTK_LIB := $(BUILD_PLAT)/$(MTK_BL)/libmtk.a

ifneq ($(LIB_MODULES-y),)
$(MTK_LIB): $(LIB_MODULE_OBJS)
	$(s)echo "  AR      $@"
	$(q)$($(ARCH)-ar) rcs $@ $^
BL31_LIBS += $(MTK_LIB)
endif

# Make next section align to page size
ifneq ($(MTK_EXTRA_LINKERFILE),)
        # mtk_align.ld MUST BE THE LAST LINKER SCRIPT!
        BL31_LINKER_SCRIPT_SOURCES += $(MTK_LINKERFILE_SOURCE)
        BL31_LINKER_SCRIPT_SOURCES += ${MTK_PLAT}/include/mtk_align.ld
endif
