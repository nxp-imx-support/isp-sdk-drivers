# Copyright 2021-2022, 2025-2026 NXP
# SPDX-License-Identifier: BSD-3-Clause

# common compiler settings

## revision selector
ifdef REV
  $(info "REVision set to $(REV)")
  CCFLAGS +=\
       -D$(REV)
  CXFLAGS +=\
       -D$(REV)
  KO_FLAGS +=\
       -D$(REV)

else
  # REV flag not required for clean and cleansub targets
  ifeq ($(MAKECMDGOALS),clean)
  else
  ifeq ($(MAKECMDGOALS),cleansub)
  else
    $(error "Target REVision not specified! Supported revisions: REV=[A0, B0]")
  endif
  endif
endif

ifndef ISPDRV_FW
  ISPDRV_FW=1
  $(warning Firmware usage not specified, defaulting to -> ISPDRV_FW=$(ISPDRV_FW).)
else
  $(info Firmware usage ISPDRV_FW=$(ISPDRV_FW).)
endif

## config
CCFLAGS +=\
  -Wall \
  -Wextra \
  -std=c11 \
  -Wno-narrowing \
  -pedantic \
  -DISPARCH9x \
  -DUGUZZI_CAMERA_CNT=8 \
  -DUGUZZI_CONNECT_COMMAND_MAX_PAYLOAD_SIZE=65536 \
  -DDDR_NOINIT="" \
  -DDDR_INIT="" \

CXFLAGS +=\
  -Wall \
  -Wextra \
  -std=c++14 \
  -Wno-narrowing \
  -pedantic \
  -DISPARCH9x \
  -DUGUZZI_CAMERA_CNT=8 \
  -DUGUZZI_CONNECT_COMMAND_MAX_PAYLOAD_SIZE=65536 \
  -DDDR_NOINIT="" \
  -DDDR_INIT="" \
