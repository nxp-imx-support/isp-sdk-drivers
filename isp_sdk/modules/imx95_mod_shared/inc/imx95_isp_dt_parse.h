/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_DT_PARSE_H
#define IMX95_ISP_DT_PARSE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "imx95_isp_devs.h"

/******************************************************************************/
/**
 * @file  imx95_isp_dev_core.h
 * @brief Functions for finding values in device tree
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
 * @brief Updates local "device" hw info with values from device tree
 * 
 * @param apDev - device holding all device tree identifires
 * @return 0 on success or negative error.
 */
int Dt_UpdateDev(IspDev_t *apDev);

/**
 * @brief Enables clocks for all DT devices that are associated with given local device.
 * 
 * @param apDev - device holding all device tree identifires
 * @return 0 on success or negative error.
 */
int dt_ClkEnableAll(IspDev_t *apDev);

/**
 * @brief Disables clocks for all DT devices that are associated with given local device.
 * 
 * @param apDev - device holding all device tree identifires
 * @return 0 on success or negative error.
 */
int dt_ClkDisableAll(IspDev_t *apDev);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_DT_PARSE_H */
