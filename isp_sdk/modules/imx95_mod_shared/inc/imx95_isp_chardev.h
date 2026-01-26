/*******************************************************************************
 * Copyright 2023-2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_CHARDEV_H
#define IMX95_ISP_CHARDEV_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  imx95_isp_chardev.h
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
void Chadev_InitVars(CharDevData_t *apChardev);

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
int CharDev_Add(IspDev_t *apIspDev, struct file_operations *apFops);

/**
 * @brief removes driver file from /dev/
 * 
 * @param apIspDev - target device
 * 
 * @details As kernel mutexes are not re-entrant we expect that device's mutex is 
 * already locked.
 */
void CharDev_Remove(IspDev_t *apIspDev);

/**
 * @brief Removes ISP_CLASS_NAME class from system
 * 
 * @details This function should be called only after all files are
 *  closed during cleanup. The class is registered automatically with first 
 *  file addition.
 */
void Chardev_UnRegisterClass(void);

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
int Chardev_GetIspDev(struct file* apFile, IspDev_t** apDev);

/**
 * @brief Configures mmap parameters based on memory type
 * 
 * @param[IN] aType - memory type
 * @param[OUT] vma - future config of mmap
 */
void Chardev_ConfigureAlloc(DtMemBlock_t *apMemBlock, struct vm_area_struct* vma);

/**
 * @brief Maps given I/O memory to the given memory region
 *
 * @param filp - file associated with the device (request)
 * @param vma - information about the mapping (offset is the absolute IO address to be mapped)
 * @return 0 on success or negative error
 */
int Chardev_MemMap(struct file* filp, struct vm_area_struct* vma);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_CHARDEV_H */
