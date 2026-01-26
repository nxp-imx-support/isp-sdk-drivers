/*******************************************************************************
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_DEV_ISP_H
#define IMX95_ISP_DEV_ISP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <linux/platform_device.h> /* Needed for compatible string matching */

#include "imx95_isp_devs.h"

/******************************************************************************/
/**
 * @file  imx95_isp_dev_isp.h
 * @brief Device file for operating ISP block of cameramix IP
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
 * @brief Register new character device for THIS_MODULE
 * 
 * @param apIspDev - associated "local" device
 * @param apDev - device created by system and passed to _probe() function
 * 
 * @return 0 on success or -Err on failure.
 * 
 * @details If err is returned, cleanup was performed so no residue persist.
 *      Mutex protects against race conditions (infinite wait).
 */
int IspDev_Register(IspDev_t *apIspDev, struct platform_device *apDev);

/**
 * @brief Unregisters and removes character device
 *
 * @param apIspDev - associated "local" device
 * 
 * @details Mutex protects against race conditions (infinite wait).
 */
void IspDev_Unregister(IspDev_t *apDev);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_DEV_ISP_H */
