/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_DEV_IOCTL_H
#define IMX95_ISP_DEV_IOCTL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "imx95_isp_devs.h"

/******************************************************************************/
/**
 * @file  imx95_isp_dev_ioctl.h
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
int IoctlDev_Register(IspDev_t *apDev);

/**
 * @brief Unregisters and removes character device
 *
 * @details Mutex protects against race conditions (infinite wait).
 */
void IoctlDev_Unregister(IspDev_t *apDev);


/**
 * @brief Entry point for all ioctl commands
 * 
 * @param apFile File that the iocontrol event happend on
 * @param aCmd id of command
 * @param aArg Command argument
 * 
 * @details This fcn resides in code shared across all *_isp.ko modules.
 */
long Ioctl_command(struct file* apFile, unsigned int aCmd, unsigned long aArg);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_DEV_IOCTL_H */
