/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_isi_ioctl.c
 * @brief Implements Ioctl file creation, actual commands are in different file
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/printk.h>
#include <linux/ioctl.h>

#include "csi_isi_dev_ioctl.h"
#include "csi_isi_chardev.h"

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

/**
 * @brief Entry point for all ioctl commands
 * 
 * @param apFile File that the iocontrol event happend on
 * @param aCmd id of command
 * @param aArg Command argument
 * 
 */
long csi_isi_Ioctl_command(struct file* apFile,
                        unsigned int aCmd,
                        unsigned long aArg);

static struct file_operations gFops = {
    .owner          = THIS_MODULE,
    .unlocked_ioctl = csi_isi_Ioctl_command,
};

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

/**
 * @brief Registers ioctl device file with system
 *
 * @return 0 on success. Negative error otherwise.
 */
int csi_isi_IoctlDev_Reg(csi_isi_Dev_t *apCsiIsiDev)
{
    if (apCsiIsiDev == NULL)
    {
        pr_err(CSI_ISI_CLASS_NAME ": Ioctl_Register -> apDev NULL.\n");
        return -1;
    }

    if (apCsiIsiDev->mDevData != NULL)
    {
        pr_warn(CSI_ISI_CLASS_NAME ": Ioctl_Register -> Device already registered...\n");
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    int ret = csi_isi_CharDev_Add(apCsiIsiDev, &gFops);

    mutex_unlock(&apCsiIsiDev->mLock);

    return ret;
}

/**
 * @brief Unregisters ioctl device from system
 */
void csi_isi_IoctlDev_UnReg(csi_isi_Dev_t *apCsiIsiDev)
{
    if (0 != mutex_lock_interruptible(&apCsiIsiDev->mLock))
    {
        return;
    }

    csi_isi_CharDev_Remove(apCsiIsiDev);

    mutex_unlock(&apCsiIsiDev->mLock);
}
