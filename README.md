<!---------------------------------------------------------------------------------
 - Copyright 2026 NXP
 - SPDX-License-Identifier: BSD-3-Clause
 -------------------------------------------------------------------------------->

## Introduction

These are the Linux kernel modules that are required by the NXP ISP SDK to operate the NEO ISP HW and the CSI, ISI HW for RAW camera image data capture and ISP preprocessing independent of V4L2 framework.

## Build instructions

**Compatibility**

This version of the ISP SDK drivers is intended for the LF_v6.12.34_2.1.0 imx-yocto-bsp release.

**Prerequisites:**

* imx-yocto-bsp build
  * follow [the imx-yocto-bsp documentation](https://www.nxp.com/docs/en/user-guide/UG10164.pdf) to setup the build environment and generate:
    * prebuild Linux kernel headers or the full Linux kernel source tree,
    * imx SDK toolchain build from imx yocto.
  * install the generated imx SDK toolchain. E.g.: to /opt/fsl-imx-xwayland/6.12-walnascar.
* export KDIR=\<path-to-linux-kernel-source\> (path to the Linux kernel source tree). E.g.:
```bash
        export KDIR=/path/to/linux/kernel/source
```
* source the environment script from imx-yocto-bsp toolchain. E.g.:
```bash
        source /opt/fsl-imx-xwayland/6.12-walnascar/environment-setup-armv8a-poky-linux
```
**Build NEO ISP driver:**

* enter isp_sdk/modules/imx95nf_isp/build-imx95-o directory
```bash
        cd isp_sdk/modules/imx95nf_isp/build-imx95-o
```
* use the make based build system to compile the driver:
```bash
        make REV=<B0 or A0> # choose silicon revision (A0 or B0)
```

**Build CSI & ISI driver:**

* enter isp_sdk/modules/csi_isi_kern/build-imx95-o directory
```bash
        cd isp_sdk/modules/csi_isi_kern/build-imx95-o
```
* use the make based build system to compile the driver:
```bash
        make REV=<B0 or A0> # choose silicon revision (A0 or B0)
```
**Generate additional dtbs:**

* apply the patch from isp_sdk/modules/imx95_mod_shared/0001-arch-arm64-camera-integration-fix.patch to the linux kernel source tree build by Yocto.
* recompile the DTB files
