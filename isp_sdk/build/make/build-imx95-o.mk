# Copyright 2023, 2025-2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

# debug version of gnu build for imx95 target

## tools definition
# defined in yocto toolchain, source </opt/fsl-imx-internal-xwayland/6.6-nanbield/>environment-setup-armv8a-poky-linux
# check if CC and CCX available
ifeq (,$(findstring aarch64-,$(CC)))
  $(error The C cross compiler is not defined (CC = $(CC)). Please, run "source environment-setup-armv8a-poky-linux" from the yocto toolchain installation (e.g. in /opt/fsl-imx-xwayland/6.6-scarthgap/).)
else ifeq (,$(findstring aarch64-,$(CXX)))
  $(error The CPP cross compiler is not defined (CXX = $(CXX)). Please, run "source environment-setup-armv8a-poky-linux" from the yocto toolchain installation (e.g. in /opt/fsl-imx-xwayland/6.6-scarthgap/).)
endif

## fetch common compiler configurations
include $(SDK_DIR)/build/make/build-flags.mk

## debug specific compiler config
CCFLAGS +=\
  -D IMX95 \
  -D LINUX_EMB \
  -O3

CXFLAGS +=\
  -D IMX95 \
  -D LINUX_EMB \
  -O3

KO_FLAGS +=\
  -D IMX95
## check if OpenCV to be used (run make <target> OCV=1)
ifdef OCV
CCFLAGS +=\
  -D OCV_ON

CXFLAGS +=\
  -D OCV_ON

EXT_LIBS += -lopencv_core -lopencv_highgui -lopencv_imgproc -lopencv_imgcodecs
endif

ifdef LT
CCFLAGS +=\
  -D LIVE_TUNE

CXFLAGS +=\
  -D LIVE_TUNE
endif

ifdef GUI
CCFLAGS +=\
  -D GUI_DEMO

CXFLAGS +=\
  -D GUI_DEMO
endif

## fetch targets and rules
include $(SDK_DIR)/build/make/build-targets.mk
