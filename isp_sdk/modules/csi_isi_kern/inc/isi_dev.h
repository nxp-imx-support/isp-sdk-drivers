/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef ISI_DEV_H
#define ISI_DEV_H

#ifdef __cplusplus
extern "C" {
#endif

#include "csi_isi_devs.h"

/******************************************************************************/
/**
 * @file  isi_dev.h
 * @brief Device file for operating ISI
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
 * @brief Register new ISI device for THIS_MODULE
 *
 * @return 0 on success or -Err on failure.
 *
 * @details If err is returned, cleanup is performed so no residue persist.
 *      Mutex protects against race conditions (infinite wait).
 */
int isi_Dev_Reg(csi_isi_Dev_t *apDev);

/**
 * @brief Unregisters and removes character device
 *
 * @details Mutex protects against race conditions (infinite wait).
 */
void isi_Dev_UnReg(csi_isi_Dev_t *apDev);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef ISI_DEV_H */
