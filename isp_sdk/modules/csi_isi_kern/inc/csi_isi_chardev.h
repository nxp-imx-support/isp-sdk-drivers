/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef CSI_ISI_CHARDEV_H
#define CSI_ISI_CHARDEV_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  csi_isi_chardev.h
 * @brief Charcter device files mangment (/dev/xxxx)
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
 * @brief Static variable initialization
 * 
 * @param apChardev - target device
 */
void csi_isi_CharDev_InitVars(csi_isi_CharDevData_t *apChardev);

/**
 * @brief Creates driver file in /dev/
 * 
 * @param apIspDev - target device
 * @param apFops - file operation structure
 * 
 * @return 0 on success negative error otherwise
 * 
 * @details As kernel mutexes are not re-entrant we expect that device's mutex is 
 * already locked.
 */
int csi_isi_CharDev_Add(csi_isi_Dev_t *apIspDev, struct file_operations *apFops);

/**
 * @brief removes driver file from /dev/
 * 
 * @param apIspDev - target device
 * 
 * @details As kernel mutexes are not re-entrant we expect that device's mutex is 
 * already locked.
 */
void csi_isi_CharDev_Remove(csi_isi_Dev_t *apIspDev);

/**
 * @brief Removes CSI_ISI__CLASS_NAME class from system
 * 
 * @details This function should be called only after all files are
 *  closed during cleanup. The class is registered automatically with first 
 *  file addition.
 */
void csi_isi_CharDev_UnRegClass(void);

/**
 * @brief Extracts control structure for given file.
 * 
 * @param[IN] apFile - target file
 * @param[OUT] apDev - device structure associated with the file
 * 
 * @return 0 on success or negative error
 * 
 * @details This is helper function for file operation callbacks.
 */
int csi_isi_CharDev_Get(struct file* apFile, csi_isi_Dev_t** apDev);

/**
 * @brief Maps given I/O memory to the given memory region
 *
 * @param filp - file associated with the device (request)
 * @param vma - information about the mapping (offset is the absolute IO address to be mapped)
 * @return 0 on success or negative error
 */
int csi_isi_CharDev_MemMap(struct file* filp, struct vm_area_struct* vma);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef CSI_ISI_CHARDEV_H */
