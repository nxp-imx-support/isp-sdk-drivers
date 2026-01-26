/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_ioctl.c
 * @brief Implements Ioctl file creation, actual commands are in different file
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/mm.h>
#include <linux/printk.h>
#include <linux/ioctl.h>

#include "imx95_isp_dev_ioctl.h"
#include "imx95_isp_chardev.h"
#include "imx95_isp_ioctl.h"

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
*                               LOCAL FUNCTIONS
==============================================================================*/

int Ioctl_MemMap(struct file* apFile, struct vm_area_struct* apVma);

static struct file_operations gFops = {
    .owner          = THIS_MODULE,
    .unlocked_ioctl = Ioctl_command,
    .mmap           = Ioctl_MemMap,
};

/**
 * @brief Allows to get virtual mapping for any mapping request
 * 
 * @param[IN] apFile File that the iocontrol event happened on
 * @param[IN/OUT] apVma - future config of mmap
 * 
 * @details This function was requested for debugging purposes by team and is a security risk.
 * Should be removed for any release.
 */
int Ioctl_MemMap(struct file* apFile, struct vm_area_struct* apVma)
{
    uint64_t lSize     = (unsigned long)(apVma->vm_end - apVma->vm_start);
    uint64_t lPhysAddr = (((uint64_t)apVma->vm_pgoff) << PAGE_SHIFT);
    int lRet           = -EINVAL;

    pr_devel(ISP_CLASS_NAME ": DevFileMmap\n\tf_path: %s\n\tstart: 0x%lx\n\tSize:%llx\n\tphyaddr: 0x%llx\n\tpgoff: 0x%lx\n\t\n", apFile->f_path.dentry->d_name.name, apVma->vm_start, lSize, lPhysAddr, apVma->vm_pgoff);

    // go for buffer-like (cached) mapping
    DtMemBlock_t lMemBlock;
    lMemBlock.MemoryType = MEM_TYPE_BUF;
    Chardev_ConfigureAlloc(&lMemBlock, apVma);

    lRet = remap_pfn_range(apVma, apVma->vm_start, __phys_to_pfn(lPhysAddr), lSize, apVma->vm_page_prot);

    if (0 == lRet)
    {
        pr_devel(ISP_CLASS_NAME ": DevFileMmap Success\n");
    }
    else
    {
        pr_err(ISP_CLASS_NAME ": DevFileMmap failed (%d)\n", lRet);
    }

    return lRet;
} // Ioctl_MemMap()

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

/**
 * @brief Registers ioctl device file with system
 *
 * @return 0 on success. Negative error otherwise.
 */
int IoctlDev_Register(IspDev_t *apIspDev)
{
    if (apIspDev == NULL)
    {
        pr_err(ISP_CLASS_NAME ": Ioctl_Register -> apDev NULL\n");
        return -1;
    }

    if (apIspDev->mDevData != NULL)
    {
        pr_warn(ISP_CLASS_NAME ": Ioctl_Register -> Device already registered...\n");
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        return -ETXTBSY;
    }

    int ret = CharDev_Add(apIspDev, &gFops);

    mutex_unlock(&apIspDev->mLock);

    return ret;
}

/**
 * @brief Unregisters ioctl device from system
 */
void IoctlDev_Unregister(IspDev_t *apIspDev)
{
    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        return;
    }

    CharDev_Remove(apIspDev);

    mutex_unlock(&apIspDev->mLock);
}
