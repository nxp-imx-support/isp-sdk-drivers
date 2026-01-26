/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/


#ifndef IMX95_ISP_IOCTL_H
#define IMX95_ISP_IOCTL_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  imx95_ioctl_wf.h
 * @brief Public header for common ioctl 
 * @details following ioctl need to be implemented in all imx95_isp kernel objects.
 * This is required so we can have common user-space code. E.g. Mshr will need to communicate
 * the same way no matter if we have .ko that expect M0 firmware or firmwareless solution.
 * NOTE: This header is intended for kernel space as well as for user space.
 * For kernel space all std types are defined by default
 * For user space <stdint.h> and <sys/ioctl.h> should be included before this header.
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

/*****************************************
 * Ioctl definitions
 ****************************************/

 #define IOCTL_FILE_NAME "cammix_io"
 #define IOCTL_FILE_PATH "/dev/"IOCTL_FILE_NAME
 
 #define GET_DMABUF_PHY_LOCATION _IOWR('I', 0x10, uint64_t*)
 
 #define CACHE_FLUSH_INVALIDATE _IOWR('I', 0x13, CacheFlushInvalidate_t*)
 #define GET_DEV_MEM_INFO _IOWR('I', 0x14, GetDevMemInfo_t*)
 
 /*==============================================================================
 *                                  TYPEDEFS
 ==============================================================================*/
 
 #pragma pack(push, 1)
 
 typedef enum
 {
     IMX95_ISP_CMD_FLUSH = 1U,
     IMX95_ISP_CMD_FLUSH_SPECIFIC,
     IMX95_ISP_CMD_INVALIDATE_SPECIFIC,
     IMX95_ISP_CMD_FLUSHINVALIDATE_SPECIFIC,
     IMX95_ISP_CMD_GET_LATEST_EVT,
 }IMX95_ISP_Flush_cmd_t;
 
 typedef struct
 {
     /** @brief Type of cache operation. 
      * @details IMX95_ISP_Flush_cmd_t defines the commands, but for exact type size we cast to uint32_t. */
     uint32_t Cmd;
     /** @brief Start of memory block to invalidate in cache */
     uint64_t lVirtualAddress;
     /** @brief Size of memory block  to invalidate in cache */
     uint64_t lSize;
 } CacheFlushInvalidate_t;
 
 typedef struct 
 {
     /** @brief [IN] Id of the hw block to querry */
     uint32_t HwId;
     /** @brief [IN] Idx of the kernel object device (from IspDevIdx_t) */
     uint32_t DevIdx;
     /** @brief [IN] Idx of memory from the device (e.g. CoreMemIdx_t, MuMemIdx_t, ...)*/
     uint32_t MemIdx;
     /** @brief [OUT] Start of mem (PHY location) */
     uint64_t Start;
     /** @brief [OUT] Size of mem */
     uint64_t Size;
     /** @brief [OUT] Name of the device (/dev/%mName%) */
     char mName[20];
 }GetDevMemInfo_t;
 
 #pragma pack(pop)
 
 
 /******** End of Ioctl definitions *************/


/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/*==============================================================================
*                                  FUNCTIONS
==============================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_IOCTL_H */
