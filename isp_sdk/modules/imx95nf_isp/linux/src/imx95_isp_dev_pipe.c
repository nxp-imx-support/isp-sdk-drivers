/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_fileops.c
 * @brief Allows proxy calls from user space to kernel space
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/init.h> /* Needed for the macros */
#include <linux/fs.h>
#include <linux/moduleparam.h> // for parameter use
#include <linux/kmod.h> // for inter_module_xxx
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/string.h> // for memset
#include <asm/io.h>

#include "imx95_isp_dev_isp.h"
#include "imx95_isp_chardev.h"
#include "imx95_isp_dev_pipe.h"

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

long PipeDev_Ioctl_command(struct file* apFile, unsigned int aCmd, unsigned long aArg);

/**
 * @brief Local variable initialization
 */
static int InitVars(IspDev_t *apIspDev)
{
    DevDataPipe_t *DevData = kmalloc(sizeof(DevDataPipe_t), GFP_KERNEL);
    apIspDev->mDevData = DevData;
    if (NULL == apIspDev->mDevData)
    {
        pr_err(ISP_CLASS_NAME" :Fail to allocate pipe data structure %s\n", apIspDev->mName);
        return -1;
    }

    init_waitqueue_head(&DevData->mEventQueue);
    DevData->mOpenCounter = 0;
    DevData->mHolder = NULL;
    if (0 != SFifo_Init(&DevData->mEventsForIspDrv, &DevData->mIspDrvEventBuf, MAX_ISPDRV_EVENT_CNT, sizeof(GetIspEvent_t)))
    {
        pr_err(ISP_CLASS_NAME" : InitVars - SFifo_Init Fail. %s\n", apIspDev->mName);
        return -1;
    }

    return 0;
}

/**
 * @brief Cleanup (removal) of the device from system
 *
 * @param apIspDev - target device
 */
static void Clean(IspDev_t *apIspDev)
{
    DevDataPipe_t *DevData = apIspDev->mDevData;

    if (DevData != NULL)
    {
        SFifo_Destroy(&DevData->mEventsForIspDrv);

        kfree(DevData);
        apIspDev->mDevData = NULL;
    }

    if (apIspDev->mCharFile.mRegistered)
    {
        CharDev_Remove(apIspDev);
    }
}

/*****************************************************************************/

/**
 * @brief Device file io callback - activates the device.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return 0 on success. Negative error otherwise.
 */
static int DevFileOpen(struct inode* apInode, struct file* apFile)
{
    int ret;
    IspDev_t *IspDev;

    if (0 != Chardev_GetIspDev(apFile, &IspDev))
    {
        return -EINVAL;
    }

    pr_devel(ISP_CLASS_NAME ": DevFileOpen %s\n", IspDev->mName);

    if (0 != mutex_lock_interruptible(&IspDev->mLock))
    {
        return -ETXTBSY;
    }

    DevDataPipe_t *DevData = IspDev->mDevData;
    if (DevData == NULL)
    {
        pr_err(ISP_CLASS_NAME ": Pipe DevFileOpen and DevData == NULL\n");
        ret = -1;
    }
    else
    {
        DevData->mOpenCounter++;
        pr_info(ISP_CLASS_NAME ": Pipe DevFileOpen -> device opened %s\n", IspDev->mName);
        ret = 0;
    }

    mutex_unlock(&IspDev->mLock);

    return ret;
}

/*****************************************************************************/

/**
 * @brief Device file io callback - deactivates the device.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return 0 on success. Negative error otherwise.
 */
static int DevFileRelease(struct inode* apInode, struct file* apFile)
{
    IspDev_t *IspDev;

    if (0 != Chardev_GetIspDev(apFile, &IspDev))
    {
        return -EINVAL;
    }

    pr_devel(ISP_CLASS_NAME ": DevFileRelease %s\n", IspDev->mName);

    if (0 != mutex_lock_interruptible(&IspDev->mLock))
    {
        return -ETXTBSY;
    }

    int ret;
    DevDataPipe_t *DevData = IspDev->mDevData;
    if (DevData == NULL)
    {
        pr_err(ISP_CLASS_NAME ": Mu DevFileRelease and DevData == NULL\n");
        ret = -1;
    }
    else if (DevData->mOpenCounter < 0)
    {
        pr_warn(ISP_CLASS_NAME ": Too many file releases.\n");
        ret = -1;
    }
    else
    {
        DevData->mOpenCounter--;
        if (DevData->mHolder == apFile)
        {
            DevData->mHolder = NULL;
        }
        ret = 0;
    }

    mutex_unlock(&IspDev->mLock);

    return ret;
}

/**
 * @brief Device file io callback - polls device if ISR fired.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return mask of waiting operations.
 */
static uint DevFilePoll(struct file* apFile, struct poll_table_struct* apPoolTbl)
{
    __poll_t mask = 0;
    IspDev_t *IspDev;

    pr_devel(ISP_CLASS_NAME ": DevFilePoll \n");

    if (0 != Chardev_GetIspDev(apFile, &IspDev))
    {
        return -EINVAL;
    }

    DevDataPipe_t *DevData = IspDev->mDevData;
    if (DevData == NULL)
    {
        return POLLERR;
    }

    /** poll_wait() Documentation
     * This function is used in support of the poll device driver entry point. The intent is for a device driver to
     * put sync into the poll table immediately entering the device poll routine, then returning a bit mask of events that
     * are currently ready. The kernel looks at the mask of events to see if something it needs is ready, and
     * suspends the process if not. */
    poll_wait(apFile, &DevData->mEventQueue, apPoolTbl);

    // POLLIN - This bit must be set if the device can be read without blocking.
    // POLLRDNORM - This bit must be set if “normal” data is available for reading. A readable device returns (POLLIN | POLLRDNORM).
    // POLLOUT - This bit is set in the return value if the device can be written to without blocking.
    // POLLWRNORM - This bit has the same meaning as POLLOUT, and sometimes it actually is the same number. A writable device returns (POLLOUT | POLLWRNORM).

    if (DevData->mEventsForIspDrv.mCount > 0)
    {
        mask |= (POLLIN | POLLRDNORM);
    }

    return mask;
}

static struct file_operations gFops = {
    .owner   = THIS_MODULE,
    .mmap    = Chardev_MemMap,
    .open    = DevFileOpen,
    .release = DevFileRelease,
    .poll    = DevFilePoll,
    .unlocked_ioctl    = PipeDev_Ioctl_command,
};

/**
 * @brief Internal function for device registration
 *
 * @param apIspDev - target device
 * @return 0 on success or -Err on failure.
 */
static int Init(IspDev_t *apIspDev)
{
    if (0 != InitVars(apIspDev))
    {
        return -1;
    }

    if (0 != CharDev_Add(apIspDev, &gFops))
    {
        pr_err(ISP_CLASS_NAME ": Fail to create device file %s\n", apIspDev->mName);
        return -1;
    }

    return 0;
}

static int AddIspDrvEvent(IspDev_t *apIspDev, GetIspEvent_t *apItem)
{
    DevDataPipe_t *DevData = apIspDev->mDevData;
    if (DevData == NULL)
    {
        pr_warn(ISP_CLASS_NAME ": AddIspDrvEvent -> DevData NULL %s\n", apIspDev->mName);
        return -1;
    }

    if (SFifo_Push(&DevData->mEventsForIspDrv, apItem))
    {
        pr_warn(ISP_CLASS_NAME ": AddIspDrvEvent -> SFifo_Push failed. %s\n", apIspDev->mName);
        return -1;
    }

    pr_info(ISP_CLASS_NAME ": AddIspDrvEvent -> event added\n");

    wake_up_interruptible(&DevData->mEventQueue);

    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

int PipeDev_Register(IspDev_t *apIspDev)
{
    if (apIspDev == NULL)
    {
        pr_err(ISP_CLASS_NAME ": PipeDev_Register -> apIspDev NULL\n");
        return -1;
    }

    if (apIspDev->mDevData != NULL)
    {
        pr_warn(ISP_CLASS_NAME ": PipeDev_Register -> Device already registered %s\n", apIspDev->mName);
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        return -ETXTBSY;
    }

    int ret = Init(apIspDev);
    if (ret != 0)
    {
        Clean(apIspDev);
    }

    mutex_unlock(&apIspDev->mLock);

    return 0;
}

/*****************************************************************************/

void PipeDev_Unregister(IspDev_t *apIspDev)
{
    if (apIspDev == NULL)
    {
        pr_err(ISP_CLASS_NAME ": PipeDev_Unregister -> apIspDev is NULL\n");
        return;
    }

    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        pr_err(ISP_CLASS_NAME ": PipeDev_Unregister -> Fail to lock mutex\n");
        return;
    }

    Clean(apIspDev);

    mutex_unlock(&apIspDev->mLock);
}

int PipeDev_AddIspDrvEvent(IspDev_t *apIspDev, GetIspEvent_t *apItem)
{
    if (apIspDev == NULL)
    {
        pr_err(ISP_CLASS_NAME ": PipeDev_AddIspDrvEvent -> apIspDev NULL\n");
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        return -ETXTBSY;
    }

    int ret = AddIspDrvEvent(apIspDev, apItem);

    mutex_unlock(&apIspDev->mLock);

    return ret;
}