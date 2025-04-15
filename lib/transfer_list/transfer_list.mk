#
# Copyright (c) 2023-2025, Arm Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

LIB_DIR		:= $(BUILD_PLAT)/lib
LIB_NAME	:= tl

SUBMODULE_BUILD	:= $(BUILD_PLAT)/lib$(LIB_NAME)

ifeq ($(DEBUG),1)
LIBTL_BUILD_TYPE	:= Debug
else
LIBTL_BUILD_TYPE	:= Release
endif

LDLIBS		:= -l$(LIB_NAME) $(LDLIBS)
INCLUDES	+= -I$(LIBTL_PATH)/include

LIB_DIRS_TO_CHECK	+= $(LIBTL_PATH)/include

LIBTL_CFLAGS := $(foreach f,$(TF_CFLAGS),	\
  $(if $(findstring -I,$(f)),			\
    -I$(realpath $(patsubst -I%,%,$(f))),	\
    $(f)))

$(LIB_DIR)/libtl.a: $(LIB_DIR)/libc.a
	$(s)echo "  CM      $@"
	$(q)cmake -S $(LIBTL_PATH) -B $(SUBMODULE_BUILD) \
		-DCMAKE_BUILD_TYPE=$(LIBTL_BUILD_TYPE) \
		-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY="$(abspath $(LIB_DIR))" \
		-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
		-DCMAKE_C_COMPILER="$($(ARCH)-cc)" \
		-DCMAKE_C_FLAGS=$(call escape-shell,$(LIBTL_CFLAGS)) \
		-DPROJECT_API=arm \
		$(if $(V),, --log-level=ERROR) > /dev/null
	$(q)cmake --build $(SUBMODULE_BUILD) -- $(if $(V),,-s) > /dev/null

libraries: $(LIB_DIR)/libtl.a
