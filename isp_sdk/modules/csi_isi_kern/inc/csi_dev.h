/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef CSI_DEV_H
#define CSI_DEV_H

#ifdef __cplusplus
extern "C" {
#endif

#include "csi_isi_devs.h"

/******************************************************************************/
/**
 * @file  csi_dev.h
 * @brief Device file for operating CSI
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
 * @brief Register new CSI device for THIS_MODULE
 *
 * @return 0 on success or -Err on failure.
 *
 * @details If err is returned, cleanup is performed so no residue persist.
 *      Mutex protects against race conditions (infinite wait).
 */
int csi_Dev_Reg(csi_isi_Dev_t *apDev);

/**
 * @brief Unregisters and removes character device
 *
 * @details Mutex protects against race conditions (infinite wait).
 */
void csi_Dev_UnReg(csi_isi_Dev_t *apDev);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef CSI_DEV_H */
