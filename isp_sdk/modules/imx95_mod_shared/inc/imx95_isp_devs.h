/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/


#ifndef IMX95_ISP_DEVS_H
#define IMX95_ISP_DEVS_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  imx95_isp_devs.h
 * @brief Define devices and their hw IO data (loading from device tree)
 *******************************************************************************/

#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/cdev.h>

#include "imx95_isp.h"

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

// class of device
#define ISP_CLASS_NAME "imx95_isp"

#ifdef OS_PLATFORM_
    #error No platform defined
#endif

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/



/**
 * @brief Memory block types that can be mmap()
 */
typedef enum
{
    /** @brief IO memory (registers) - no cache,... */
    MEM_TYPE_IO, 
    /** @brief Normal RAM memory - with cache,... */
    MEM_TYPE_BUF, 
}DtMemType_t;

/**
 * @brief Structure used for defining mapped regions
 *
 */
typedef struct
{
    /** @brief Device tree node's compatible string */
    const char mCompatible[30];
    /** @brief Device tree node's full name string */
    const char mFullName[30];
    /** @brief Start address of the block containing IO registers (From ref. manual) */
    uint64_t mStartPhyAddr;
    /** @brief Maximum mappable size for this block (mapped region always starts @ mStartPhyAddr)*/
    uint64_t mMaxSize;
    /** @brief Memory type, used to select flags that will be passed to vm_flags_set() during mapping */
    DtMemType_t MemoryType;
} DtMemBlock_t;

typedef struct
{
    /** @brief Device tree node's compatible string */
    const char mCompatible[30];
    /** @brief Device tree node's full name string */
    const char mFullName[30];
    /** @brief index of the interrupt within given node */
    int mIrqIdx;
    /** @brief Global system identifier for the IRQ */
    int mIrqId;
} DtIrq_t;

typedef struct
{
    /** @brief Device tree node's compatible string */
    const char mCompatible[30];
    /** @brief Device tree node's full name string */
    const char mFullName[30];
} DtClk_t;

typedef struct
{
    /** @brief Linux device structure */
    struct device* mdev;
    /** @brief Linux Charcter device structure for file ops */
    struct cdev mCdev;
    /** @brief Guard so the device will be registered only once */
    bool mRegistered;
    /** @brief Linux Device id (contains both major and minor) */
    dev_t mMinorDevNo;
} CharDevData_t;

/** @brief Structure defining minor device IO specification (from ref.manual)
 */
typedef struct
{
    /** @brief Index of device within this driver */
    int mDeviceIdx;
    /** @brief Minor device name (will also be used for /dev/file_name) */
    const char mName[20];
    /** @brief contains all mappable regions for this device */
    DtMemBlock_t *mMemBlocks;
    /** @brief contains all IRQs for this device */
    DtIrq_t *mIrqs;
    /** @brief contains all devices which need their power and clock enabled for a device to work (enabled on device activation) */
    DtClk_t *mClks;
    /** @brief type of minor device */
    IspDevType_t mType;
    /** @brief Data for creating character file */
    CharDevData_t mCharFile;
    /** @brief Device type specific data */
    void *mDevData;

    /** @brief mutex protecting this structure members - kernel mutex is NOT recursive */
    struct mutex mLock;
} IspDev_t;

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/**
 * @brief Devices them self
 */
extern IspDev_t gIspDevs[ISPDEV_COUNT];

/*==============================================================================
*                                  FUNCTIONS
==============================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_DEVS_H */
