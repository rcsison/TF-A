#
# Copyright (c) 2023-2025, Arm Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

LIBTL_DIR	:= $(BUILD_PLAT)/lib
LIBTL_NAME	:= tl

INCLUDES	+= -I$(LIBTL_PATH)/include

ifeq ($(TRANSFER_LIST), 1)
ifeq ($(DEBUG),1)
LIBTL_BUILD_TYPE	:= Debug
else
LIBTL_BUILD_TYPE	:= Release
endif

LDLIBS		:= -l$(LIBTL_NAME) $(LDLIBS)
LIBTL_CFLAGS := $(foreach f,$(TF_CFLAGS),	\
  $(if $(findstring -I,$(f)),			\
    -I$(realpath $(patsubst -I%,%,$(f))),	\
    $(f)))

$(LIBTL_DIR)/libtl.a: $(LIBTL_DIR)/libc.a
	$(s)echo "  CM      $@"
	$(q)cmake -S $(LIBTL_PATH) -B $(BUILD_PLAT)/lib$(LIBTL_NAME) \
		-DCMAKE_BUILD_TYPE=$(LIBTL_BUILD_TYPE) \
		-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY="$(abspath $(LIBTL_DIR))" \
		-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
		-DCMAKE_C_COMPILER="$($(ARCH)-cc)" \
		-DCMAKE_C_FLAGS=$(call escape-shell,$(LIBTL_CFLAGS)) \
		-DPROJECT_API=arm \
		$(if $(V),, --log-level=ERROR) > /dev/null
	$(q)cmake --build $(BUILD_PLAT)/lib$(LIBTL_NAME) -- $(if $(V),,-s) > /dev/null

libraries: $(LIBTL_DIR)/libtl.a
endif
