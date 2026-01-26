/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef CSI_ISI_DEV_IOCTL_H
#define CSI_ISI_DEV_IOCTL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "csi_isi_devs.h"

/******************************************************************************/
/**
 * @file  csi_isi_dev_ioctl.h
 * @brief Device file for ioctl interface (common to all devices)
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/*==============================================================================
*                                  FUNCTIONS
==============================================================================*/

/**
 * @brief Register ioctl device for THIS_MODULE
 *
 * @return 0 on success or -Err on failure.
 *
 * @details If err is returned, cleanup is performed so no residue persist.
 *      Mutex protects against race conditions (infinite wait).
 */
int csi_isi_IoctlDev_Reg(csi_isi_Dev_t *apDev);

/**
 * @brief Unregisters and removes character device
 *
 * @details Mutex protects against race conditions (infinite wait).
 */
void csi_isi_IoctlDev_UnReg(csi_isi_Dev_t *apDev);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef CSI_ISI_DEV_IOCTL_H */
