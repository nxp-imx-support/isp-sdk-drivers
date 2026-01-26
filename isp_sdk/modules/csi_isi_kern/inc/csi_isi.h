/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/


#ifndef CSI_ISI_H
#define CSI_ISI_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  csi_isi.h
 * @brief Public header for csi_isi.ko
 * @details Note that only ioctl device file defined here, the rest of information is
 * obtained via ioctl calls
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

/*****************************************
 * Ioctl definitions
 ****************************************/

#define CSI_ISI_IOCTL_FILE_NAME "itec_io"
#define CSI_ISI_IOCTL_FILE_PATH "/dev/"CSI_ISI_IOCTL_FILE_NAME

#define CSI_ISI_GET_DMABUF_PHY_LOCATION    _IOWR('I', 0x10, uint64_t*)

#define CSI_ISI_CACHE_FLUSH_INVALIDATE     _IOWR('I', 0x13, csi_isi_CacheFlushInvalidate_t*)
#define CSI_ISI_GET_DEV_MEM_INFO           _IOWR('I', 0x14, csi_isi_GetDevMemInfo_t*)

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

#pragma pack(push, 1)

typedef enum
{
    CSI_ISI_CMD_FLUSH = 1U,
    CSI_ISI_CMD_FLUSH_SPECIFIC,
    CSI_ISI_CMD_INVALIDATE_SPECIFIC,
    CSI_ISI_CMD_FLUSHINVALIDATE_SPECIFIC,
}CSI_ISI_Flush_cmd_t;

typedef struct
{
    /** @brief Type of cache operation. 
     * @details CSI_ISI_Flush_cmd_t defines the commands, but for exact type size we cast to uint32_t. */
    uint32_t Cmd;
    /** @brief Start of memory block to invalidate in cache */
    uint64_t lVirtualAddress;
    /** @brief Size of memory block  to invalidate in cache */
    uint64_t lSize;
} csi_isi_CacheFlushInvalidate_t;

typedef struct 
{
    /** @brief [IN] Id of the hw block to querry */
    uint32_t    HwId;
    /** @brief [IN] Idx of the kernel object device (from csi_isi_DevIdx_t) */
    uint32_t    DevIdx;
    /** @brief [IN] Idx of memory from the device (e.g. CoreMemIdx_t, MuMemIdx_t, ...)*/
    uint32_t    MemIdx;
    /** @brief [OUT] Start of mem (PHY location) */
    uint64_t    Start;
    /** @brief [OUT] Size of mem */
    uint64_t    Size;
    /** @brief [OUT] Name of the device (/dev/%mName%) */
    char        mName[20];
} csi_isi_GetDevMemInfo_t;

#pragma pack(pop)


/******** End of Ioctl definitions *************/


/**
 * @brief Device list (Device indexes)
 */
typedef enum
{
    DEV_IOCTL,
    DEV_CSI,
    DEV_ISI_CHN0,
    DEV_ISI_CHN1,
    DEV_ISI_CHN2,
    DEV_ISI_CHN3,
    // DEV_ISI_CHN4,
    // DEV_ISI_CHN5,
    // DEV_ISI_CHN6,
    // DEV_ISI_CHN7,
    DEV_COUNT
} csi_isi_DevIdx_t;

/**
 * @brief List of memory blocks in ISI device (indexes)
 */
typedef enum
{
    /** @brief Core registers of camera mix block */
    ISI_MEM_REGS,

    ISI_MEM_CNT
} isi_MemIdx_t;

/**
 * @brief Indexes of IRQs for ISI device.
 */
typedef enum
{
    /** @brief Activity on ISI */
    ISI_IRQ,

    ISI_IRQ_CNT,
} isi_IrqIdx_t;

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

#endif /* #ifndef CSI_ISI_H */
