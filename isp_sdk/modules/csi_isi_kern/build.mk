#  /*******************************************************************************
#   * Copyright 2024, 2026 NXP
#   *
#   * # SPDX-License-Identifier: BSD-3-Clause
#  ******************************************************************************/

MODULE_NAME := csi_isi_kern

OUT_KO = $(MODULE_NAME).ko

# Path to root of source file. The directory must contain root Kbuild file for the module.
KO_SRC_DIR =  $(CURDIR)/../src
