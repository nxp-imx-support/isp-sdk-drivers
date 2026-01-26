/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_ioctl_cmds.c
 * @brief Implements Ioctl command processing
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/fd.h>
#include <linux/printk.h>
#include <linux/device.h>

#include "imx95_isp_dev_pipe_cmds.h"
#include "imx95_isp_dev_pipe.h"
#include "imx95_isp_chardev.h"

#include "comm.h"

#include "timestamps.h"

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

static long GetEvent(IspDev_t *apIspDev, DevDataPipe_t *apDevData, unsigned long aArg)
{
    GetIspEvent_t NewIspDrvEvent;

    if (0 != SFifo_Pop(&apDevData->mEventsForIspDrv, &NewIspDrvEvent))
    {
        pr_err(ISP_CLASS_NAME ": GetEvent - SFifo_Pop() fail.\n");
        return -EAGAIN;
    }

    if (copy_to_user((void *)aArg, &NewIspDrvEvent, sizeof(GetIspEvent_t)))
    {
        pr_err(ISP_CLASS_NAME ": GetEvent - copy_to_user() fail.\n");
        return -EIO;
    }

    return 0;
}

/**
 * @brief Indicates that client wants to allocate a pipe
 *
 * @param aArg - not used
 */
static long AllocReq(IspDev_t *apIspDev, DevDataPipe_t *apDevData, unsigned long aArg, struct file* apFile)
{
    (void)aArg;

    if (NULL != apDevData->mHolder)
    {
        pr_warn(ISP_CLASS_NAME ": AllocReq - Already allocated.\n");
        // device already allocated
        return -EPERM;
    }

    pr_info(ISP_CLASS_NAME ": AllocReq - Pipe allocated: %s .\n", apIspDev->mName);
    apDevData->mHolder = apFile;

    return 0;
}

static long ScheduleTask(IspDev_t *apIspDev, DevDataPipe_t *apDevData, unsigned long aArg)
{
    ScheduleTask_t RxCmd;
    if (copy_from_user(&RxCmd, (void*)aArg, sizeof(ScheduleTask_t)))
    {
        pr_err(ISP_CLASS_NAME ": ScheduleTask - copy_from_user() fail.\n");
        return -EIO;
    }

    uint32_t data[4U] = {0U, (uint32_t)(RxCmd.mTaskAddr >> 32U), (uint32_t) RxCmd.mTaskAddr, 0xBU};
    COMM_readMessage(apIspDev->mDeviceIdx - ISPDEV_MU1, (void *) data, sizeof(data));

    return 0;
}

static long SetMode(IspDev_t *apIspDev, DevDataPipe_t *apDevData, unsigned long aArg)
{
    /* No clue how this works... on my side a channel is expected. */
    ScheduleTask_t RxCmd;
    if (copy_from_user(&RxCmd, (void *)aArg, sizeof(ScheduleTask_t)))
    {
        pr_err(ISP_CLASS_NAME ": ScheduleTask - copy_from_user() fail.\n");
        return -EIO;
    }

    // TODO nxf90122 Need to track if channel activated streaming, if that channel is closed (device file open count == 0) and
    // streamin is still active, we need to change back to M2M

    uint32_t data[4U] = {0U};
    #if 0
    if (true == streaming_requested)
    {
        /* Don't know where to get the streaming channel */
        data[2U] = streaming_channel;
        data[3U] = 0x05U;
    }
    else
    {
        data[3U] = 0x06;
    }
    #endif
    COMM_readMessage(apIspDev->mDeviceIdx - ISPDEV_MU1, (void *) data, sizeof(data));
    return -1;
}

extern uint8_t g_measurement_buffer[sizeof(struct timestamps) * NUMBER_OF_ISM_STAT_LINES];
static long GetMeta(IspDev_t *apIspDev, DevDataPipe_t *apDevData, unsigned long aArg)
{
    /* No clue how this works... on my side a channel is expected. */
    GetMetaData_t RxCmd;
    if (copy_from_user(&RxCmd, (void *)aArg, sizeof(GetMetaData_t)))
    {
        pr_err(ISP_CLASS_NAME ": GetMeta - copy_from_user() fail.\n");
        return -EIO;
    }

    memcpy(RxCmd.mData, g_measurement_buffer+sizeof(struct timestamps)*RxCmd.mIndex, sizeof(struct timestamps));

    if (copy_to_user((void *)aArg, &RxCmd, sizeof(GetMetaData_t)))
    {
        pr_err(ISP_CLASS_NAME ": GetMeta - copy_to_user() fail.\n");
        return -EIO;
    }

    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/



/**
 * @brief Handler for all ioctl commands
 *
 * @param apFile - not used (ioctl file handle)
 * @param aCmd - ioctl command id
 * @param aArg - command parameters (IN and OUT)
 * @return 0 on success or -Err on failure.
 */
long PipeDev_Ioctl_command(struct file* apFile, unsigned int aCmd, unsigned long aArg)
{
    pr_info(ISP_CLASS_NAME ": PipeDev_Ioctl_command, cmd: 0x%x\n", aCmd);

    IspDev_t *IspDev;

    if (0 != Chardev_GetIspDev(apFile, &IspDev))
    {
        pr_err(ISP_CLASS_NAME ": AllocReq - Fail to get IspDev\n");
        return -EINVAL;
    }

    if (0 != mutex_lock_interruptible(&IspDev->mLock))
    {
        return -ETXTBSY;
    }

    long ret;

    DevDataPipe_t *DevData = (DevDataPipe_t *)IspDev->mDevData;
    if (DevData == NULL)
    {
        pr_err(ISP_CLASS_NAME ": AllocReq - DevData NULL\n");
        ret = -ENOENT;
    }
    else
    {
        switch (aCmd)
        {
            case ISP_GET_LATEST_EVENT:
                ret = GetEvent(IspDev, DevData, aArg);
                break;

            case ISP_ALLOC_REQ_EVENT:
                ret = AllocReq(IspDev, DevData, aArg, apFile);
                break;

            case ISP_SCHEDULE_TASK:
                ret = ScheduleTask(IspDev, DevData, aArg);
                break;

            case ISP_CHANGE_MODE:
                ret = SetMode(IspDev, DevData, aArg);
                break;

            case ISP_GET_META:
                ret = GetMeta(IspDev, DevData, aArg);
                break;

            default:
                pr_warn(ISP_CLASS_NAME ": unknown cmd: 0x%x\n", aCmd);
                ret = -EINVAL;
                break;
        }
    }

    mutex_unlock(&IspDev->mLock);

    return ret;
}
