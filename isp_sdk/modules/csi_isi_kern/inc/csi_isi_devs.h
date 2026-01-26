/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/


#ifndef CSI_ISI_DEVS_H
#define CSI_ISI_DEVS_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  csi_isi_devs.h
 * @brief Define devices and their hw IO data (loading from device tree)
 *******************************************************************************/

#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/cdev.h>

#include "csi_isi.h"

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

// class of device
#define CSI_ISI_CLASS_NAME "imx95_itec_csi_isi"

#ifdef OS_PLATFORM_
    #error No platform defined
#endif

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

/**
 * @brief Sub-device types in this module
 */
typedef enum
{
    /** @brief Io-control device */
    DEV_TYPE_IOCTL,
    /** @brief CSI device */
    DEV_TYPE_CSI,
    /** @brief ISI device */
    DEV_TYPE_ISI,
}csi_isi_DevType_t;

/**
 * @brief Memory block types that can be mmap()
 */
typedef enum
{
    /** @brief IO memory (registers) - no cache,... */
    MEM_TYPE_IO, 
    /** @brief Normal RAM memory - with cache,... */
    MEM_TYPE_BUF, 
}csi_isi_DtMemType_t;

/**
 * @brief Structure used for defining mapped regions
 *
 */
typedef struct
{
    /** @brief Device tree node's compatible string */
    const char              mCompatible[30];
    /** @brief Device tree node's full name string */
    const char              mFullName[30];
    /** @brief Start address of the block containing IO registers (From ref. manual) */
    uint64_t                mStartPhyAddr;
    /** @brief Maximum mappable size for this block (mapped region always starts @ mStartPhyAddr)*/
    uint64_t                mMaxSize;
    /** @brief Memory type, used to select flags that will be passed to vm_flags_set() during mapping */
    csi_isi_DtMemType_t     MemoryType;
} csi_isi_DtMemBlock_t;

typedef struct
{
    /** @brief Device tree node's compatible string */
    const char  mCompatible[30];
    /** @brief Device tree node's full name string */
    const char  mFullName[30];
    /** @brief index of the inerrupt within given node */
    int         mIrqIdx;
    /** @brief Global system identifier for the IRQ */
    int         mIrqId;
} csi_isi_DtIrq_t;

typedef struct
{
    /** @brief Device tree node's compatible string */
    const char mCompatible[30];
    /** @brief Device tree node's full name string */
    const char mFullName[30];
} csi_isi_DtClk_t;

typedef struct
{
    /** @brief Linux device structure */
    struct device*  mdev;
    /** @brief Linux Charcter device structure for file ops */
    struct cdev     mCdev;
    /** @brief Guard so the device will be registered only once */
    bool            mRegistered;
    /** @brief Linux Device id (contains both major and minor) */
    dev_t           mMinorDevNo;
} csi_isi_CharDevData_t;

/** @brief Structure defining minor device IO specification (from ref.manual)
 */
typedef struct
{
    /** @brief Index of device within this driver */
    int                     mDeviceIdx;
    /** @brief Minor device name (will also be used for /dev/file_name) */
    const char              mName[20];
    /** @brief contains all mappable regions for this device */
    csi_isi_DtMemBlock_t*   mMemBlocks;
    /** @brief contains all IRQs for this device */
    csi_isi_DtIrq_t*        mIrqs;
    /** @brief contains all devices which need their power and clock enabled for a device to work (enabled on device activation) */
    csi_isi_DtClk_t*        mClks;
    /** @brief type of minor device */
    csi_isi_DevType_t       mType;
    /** @brief Data for creating character file */
    csi_isi_CharDevData_t   mCharFile;
    /** @brief Device type specic data */
    void*                   mDevData;
    /** @brief mutex protecting this structure members - kernel mutex is NOT recursive */
    struct mutex            mLock;
} csi_isi_Dev_t;

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/**
 * @brief Devices them self
 */
extern csi_isi_Dev_t gCsiIsiDevs[DEV_COUNT];

/*==============================================================================
*                                  FUNCTIONS
==============================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* #ifndef CSI_ISI_DEVS_H */
