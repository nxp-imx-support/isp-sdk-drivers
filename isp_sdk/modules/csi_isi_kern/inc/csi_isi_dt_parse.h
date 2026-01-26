/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef CSI_ISI_DT_PARSE_H
#define CSI_ISI_DT_PARSE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "csi_isi_devs.h"

/******************************************************************************/
/**
 * @file  csi_isi_dev_core.h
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
int csi_isi_Dt_UpdateDev(csi_isi_Dev_t *apDev);

/**
 * @brief Enables clocks for all DT devices that are associated with given local device.
 * 
 * @param apDev - device holding all device tree identifires
 * @return 0 on success or negative error.
 */
int csi_isi_Dt_ClkEnaAll(csi_isi_Dev_t *apDev);

/**
 * @brief Disables clocks for all DT devices that are associated with given local device.
 * 
 * @param apDev - device holding all device tree identifires
 * @return 0 on success or negative error.
 */
void csi_isi_Dt_ClkDisAll(csi_isi_Dev_t *apDev);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef CSI_ISI_DT_PARSE_H */
