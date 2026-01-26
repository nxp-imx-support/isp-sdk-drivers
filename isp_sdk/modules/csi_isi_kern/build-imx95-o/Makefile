#  /*******************************************************************************
#   * Copyright 2024, 2026 NXP
#   *
#   * SPDX-License-Identifier: BSD-3-Clause
#  ******************************************************************************/

# find isp_sdk root directory
SDK_DIR :=$(shell pwd | grep -o ".*/isp_sdk")
ifeq ($(SDK_DIR),)
$(error The project is being compiled out of ISP SDK tree directory. Terminating)
endif

# global build include
include $(SDK_DIR)/build/make/$(notdir $(CURDIR)).mk
