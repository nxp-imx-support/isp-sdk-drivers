/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_isi_chardev.c
 * @brief Charcter device files mangment (/dev/xxxx)
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/printk.h>
#include <linux/cdev.h> // Char device structure
#include <linux/mm.h> // mmap, VM_RESERVED

#include "csi_isi_devs.h"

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

/** @brief Major device number (for the root device) */
static dev_t gMajorDevNo = 0;
/** @brief driver class */
static struct class* gDriverClass = NULL;

/*==============================================================================
*                         LOCAL FUNCTION PROTOTYPES
==============================================================================*/

void csi_isi_CharDev_InitVars(csi_isi_CharDevData_t* apChardev);

int csi_isi_CharDev_Add(csi_isi_Dev_t* apCsiIsiDev, struct file_operations* apFops);

void csi_isi_CharDev_Remove(csi_isi_Dev_t* apCsiIsiDev);

void csi_isi_CharDev_UnRegClass(void);

int csi_isi_CharDev_Get(struct file* apFile, csi_isi_Dev_t** apDev);

int csi_isi_CharDev_MemMap(struct file* filp, struct vm_area_struct* vma);

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

/* TODO: make the file or part of the file common between drivers, if possible */

/**
 * @brief Registers drive class with the system
 * 
 * @return 0 on success or negative error
 * 
 * @details all files share the same driver class. During cleanup, a call to
 * Chardev_UnRegisterClass() should be made before exiting.
 */
static int CharDev_RegisterClass(void)
{
    if (gDriverClass != NULL)
    {
        // this is ok, we just reuse already registered class
        pr_devel(CSI_ISI_CLASS_NAME ": device class already registered .\n");
        return 0;
    }

    // allocate minor numbers for given all devices
    // NOTEs:
    // - device's minor number is the same as its index in gCsiIsiDevs[]
    // - major number allocated dynamically and returned within output variable gMajorDevNo
    if (0 != alloc_chrdev_region(   &gMajorDevNo,
                                    0,
                                    DEV_COUNT,
                                    CSI_ISI_CLASS_NAME))
    {
        pr_err(CSI_ISI_CLASS_NAME ": device class number allocation failed.\n");
        return -EBADF;
    }

    // create device class
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    if (IS_ERR(gDriverClass = class_create(CSI_ISI_CLASS_NAME)))
#else
    if (IS_ERR(gDriverClass = class_create(THIS_MODULE, CSI_ISI_CLASS_NAME)))
#endif
    {
        gDriverClass = NULL;
        pr_err(CSI_ISI_CLASS_NAME ": device class creation failed.\n");
        return -EFAULT;
    }

    return 0;
}

/**
 * @brief Removes target device file from system
 * 
 * @param apCsiIsiDev - target device
 */
static void CharDev_Deinit(csi_isi_Dev_t *apCsiIsiDev)
{
    if (apCsiIsiDev->mCharFile.mRegistered)
    {
        cdev_del(&apCsiIsiDev->mCharFile.mCdev);
        apCsiIsiDev->mCharFile.mRegistered = false;
    }
    if (apCsiIsiDev->mCharFile.mdev != NULL)
    {
        device_destroy(gDriverClass, apCsiIsiDev->mCharFile.mMinorDevNo);
        apCsiIsiDev->mCharFile.mdev = NULL;
    }

}

/**
 * @brief Registers device file with the system
 * 
 * @param apCsiIsiDev - target device
 * @param apFops - file operation callbacks
 * 
 * @return 0 on success negative error otherwise 
 */
static int CharDev_Init(        csi_isi_Dev_t   *apCsiIsiDev,
                        struct  file_operations *apFops)
{
    int lMajorDevId;
    int lRet;

    if (apCsiIsiDev->mCharFile.mRegistered)
    {
        pr_err(CSI_ISI_CLASS_NAME ": device already registered.\n");
        return -EEXIST;
    }

    // register driver clas if not already regitered
    lRet = CharDev_RegisterClass();
    if (0 != lRet)
    {
        return lRet;
    }

    // compute device number 
    // -> combination of fixed Major device number and device index (minor number)
    lMajorDevId = MAJOR(gMajorDevNo);
    apCsiIsiDev->mCharFile.mMinorDevNo = MKDEV( lMajorDevId,
                                                apCsiIsiDev->mDeviceIdx);

    // initialize the new device
    struct cdev *lpCdev = &apCsiIsiDev->mCharFile.mCdev;
    cdev_init(lpCdev, apFops);
    lpCdev->owner = THIS_MODULE;
    lpCdev->dev   = apCsiIsiDev->mCharFile.mMinorDevNo;

    // add device to the system (from this point onwards the device can be used)
    if (cdev_add(   lpCdev,
                    lpCdev->dev,
                    1))
    {
        pr_err(CSI_ISI_CLASS_NAME ": device registration failed.\n");
        return -ENODEV;
    } // if device registration failed
    else
    {
        apCsiIsiDev->mCharFile.mRegistered = true;
    }

    // create the actual character device
    apCsiIsiDev->mCharFile.mdev = device_create(  gDriverClass,
                                                NULL,
                                                lpCdev->dev,
                                                NULL,
                                                apCsiIsiDev->mName);

    if (IS_ERR(apCsiIsiDev->mCharFile.mdev))
    {
        apCsiIsiDev->mCharFile.mdev = NULL;
        pr_err(CSI_ISI_CLASS_NAME ": driver device creation failed.\n");
        CharDev_Deinit(apCsiIsiDev);
        return -ENXIO;
    }

    return 0;
}

/**
 * @brief Configures mmap parameters based on memory type
 * 
 * @param[IN] aType - memory type
 * @param[OUT] vma - future config of mmap
 */
static void CharDev_ConfigureAlloc(         csi_isi_DtMemType_t aType,
                                    struct  vm_area_struct*     vma)
{
    vm_flags_t lFlags;

    switch (aType)
    {
    case MEM_TYPE_IO:
        lFlags = VM_IO;
        vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
        break;
    
    default:
        lFlags = 0;
        vma->vm_page_prot = pgprot_cached(vma->vm_page_prot);
        break;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
        vm_flags_set(vma, lFlags);
#else
        vma->vm_flags |= lFlags;
#endif
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

void csi_isi_CharDev_InitVars(csi_isi_CharDevData_t *apChardev)
{
    apChardev->mdev = NULL;
    apChardev->mRegistered = false;
}

int csi_isi_CharDev_Add(        csi_isi_Dev_t*      apCsiIsiDev,
                        struct  file_operations*    apFops)
{
    pr_devel(CSI_ISI_CLASS_NAME ": initializing device file %s\n", apCsiIsiDev->mName);
    int lRet = CharDev_Init(apCsiIsiDev, apFops);
    if (lRet != 0)
    {
        pr_err(CSI_ISI_CLASS_NAME ": /dev/%s not registered.\n", apCsiIsiDev->mName);
    }
    else
    {
        pr_info(CSI_ISI_CLASS_NAME ": /dev/%s registered under major id: %u\n", apCsiIsiDev->mName, MAJOR(gMajorDevNo));
    }

    return lRet;
}

void csi_isi_CharDev_Remove(csi_isi_Dev_t*    apCsiIsiDev)
{
    // *** initialize device file ***
    pr_devel(CSI_ISI_CLASS_NAME ": removing ioctl device file /dev/%s...\n", apCsiIsiDev->mName);

    CharDev_Deinit(apCsiIsiDev);

    // *** initialize device file ***
    pr_devel(CSI_ISI_CLASS_NAME ": device file removed /dev/%s.\n", apCsiIsiDev->mName);
}

void csi_isi_CharDev_UnRegClass(void)
{
    if (gDriverClass != NULL)
    {
        class_destroy(gDriverClass);
        gDriverClass = NULL;
    }

    if (gMajorDevNo != 0)
    {
        unregister_chrdev_region(gMajorDevNo, DEV_COUNT);
        gMajorDevNo = 0;
    }
}

int csi_isi_CharDev_Get(struct  file*           apFile,
                                csi_isi_Dev_t** apDev)
{
    int lMinorDevIdx = MINOR(apFile->f_inode->i_cdev->dev);
    if (0 > lMinorDevIdx || lMinorDevIdx >= DEV_COUNT)
    {
        return -1;
    }

    if (apDev != NULL)
    {
        *apDev = &gCsiIsiDevs[lMinorDevIdx];
    }

    return 0;
}

int csi_isi_CharDev_MemMap( struct file*            filp,
                            struct vm_area_struct*  vma)
{
    uint64_t    lSize           = (unsigned long)(vma->vm_end - vma->vm_start);
    uint64_t    lPhysAddr       = (((uint64_t)vma->vm_pgoff) << PAGE_SHIFT);
    int         lRet            = -EINVAL;
    bool        TargetRegFound  = false;
    uint16_t    lBlockIdx;    
    csi_isi_Dev_t* lCsiIsiDev;

    // extract device control structure
    if (0 != csi_isi_CharDev_Get(filp, &lCsiIsiDev))
    {
        pr_err(CSI_ISI_CLASS_NAME ": DevFileMmap, no devdata associated with file.\n");
        return -EFAULT;
    }

    // verify that device have mappable regions
    if (lCsiIsiDev->mMemBlocks == NULL)
    {
        pr_err(CSI_ISI_CLASS_NAME ": DevFileMmap, no memory regions found.\n");
        return -EFAULT;
    }

    pr_devel(   CSI_ISI_CLASS_NAME ": DevFileMmap\n\tf_path: %s\n\tstart: 0x%lx\n\tSize:%llx\n\tphyaddr: 0x%llx\n\tpgoff: 0x%lx\n\tdevname: %s\n",
                filp->f_path.dentry->d_name.name,
                vma->vm_start,
                lSize,
                lPhysAddr,
                vma->vm_pgoff,
                lCsiIsiDev->mName);

    lBlockIdx = 0;

    // find target region in device specification
    if (lCsiIsiDev->mMemBlocks != NULL)
    {
        while ( *lCsiIsiDev->mMemBlocks[lBlockIdx].mCompatible != 0 &&
                *lCsiIsiDev->mMemBlocks[lBlockIdx].mFullName != 0)
        {
            if (lCsiIsiDev->mMemBlocks[lBlockIdx].mStartPhyAddr == lPhysAddr)
            {
                // verify that the requested size is not over the limit
                if (lSize >= lCsiIsiDev->mMemBlocks[lBlockIdx].mMaxSize)
                {
                    TargetRegFound = true;
                }
                else
                {
                    pr_err( CSI_ISI_CLASS_NAME ": DevFileMmap - wrong region size, expected %lld, got %lld\n",
                            lCsiIsiDev->mMemBlocks[lBlockIdx].mMaxSize,
                            lSize);
                }
                break;
            }
            lBlockIdx++;
        }
    }
    else
    {
        pr_err(CSI_ISI_CLASS_NAME ": DevFileMmap - target device have no memory blocks.\n");
    }

    if (TargetRegFound)
    {
        CharDev_ConfigureAlloc(lCsiIsiDev->mMemBlocks[lBlockIdx].MemoryType, vma);

        lRet = remap_pfn_range( vma,
                                vma->vm_start,
                                __phys_to_pfn(lPhysAddr),
                                lSize,
                                vma->vm_page_prot);
    }
    else
    {
        pr_err(CSI_ISI_CLASS_NAME ": DevFileMmap block not found.\n");
        lRet = -EINVAL;
    }

    if (0 == lRet)
    {
        pr_devel(CSI_ISI_CLASS_NAME ": DevFileMmap Success.\n");
    }
    else
    {
        pr_err(CSI_ISI_CLASS_NAME ": DevFileMmap failed (%d).\n", lRet);
    }

    return lRet;
}