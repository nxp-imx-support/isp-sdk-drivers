/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_isi_main.c
 * @brief Allows proxy calls from user space to kernel space
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/init.h> /* Needed for the macros */
#include <linux/of.h> /* Needed for device tree search */
#include <linux/of_irq.h> /* Needed for device tree search */
#include <linux/of_reserved_mem.h> /* Needed for device tree search */
#include <linux/platform_device.h> /* Needed for compatible string matching */
#include <linux/pm_runtime.h> /* Needed to enable runtime pwr managment for this module */

#include "csi_isi_devs.h"
#include "csi_isi_dev_ioctl.h"
#include "csi_isi_dt_parse.h"
#include "csi_isi_chardev.h"
#include "isi_dev.h"
#include "csi_dev.h"


/**
 * @brief Registers given device based on its type
 * 
 * @param apCsiIsiDev - target device
 * @return 0 on success or negative error code.
 */
static int RegisterDevice(csi_isi_Dev_t *apCsiIsiDev)
{
    switch (apCsiIsiDev->mType)
    {
        case DEV_TYPE_IOCTL:
            return csi_isi_IoctlDev_Reg(apCsiIsiDev);
        case DEV_TYPE_ISI:
            return isi_Dev_Reg(apCsiIsiDev);
        case DEV_TYPE_CSI:
            return csi_Dev_Reg(apCsiIsiDev);
        default:
            return -1;
    }
}

/**
 * @brief Unregisters given device based on its type
 * 
 * @param apDev - target device
 * @return 0 on success or negative error code.
 */
static void UnRegisterDevice(csi_isi_Dev_t *apDev)
{
    switch (apDev->mType)
    {
        case DEV_TYPE_IOCTL:
            csi_isi_IoctlDev_UnReg(apDev);
            break;
        case DEV_TYPE_ISI:
            isi_Dev_UnReg(apDev);
            break;
        case DEV_TYPE_CSI:
            csi_Dev_UnReg(apDev);
            break;
    }
}

/**
 * @brief Removes all registered device and performs cleanup
 */
static void Cleanup(void)
{
    for (int lDevIdx = 0; lDevIdx < DEV_COUNT; lDevIdx++)
    {
        UnRegisterDevice(&gCsiIsiDevs[lDevIdx]);
        csi_isi_Dt_ClkDisAll(&gCsiIsiDevs[lDevIdx]);
    }
    csi_isi_CharDev_UnRegClass();
}

/**
 * @brief module initialization function
 * 
 * @return 0 for successful driver registration
 */
static int __init csi_isi_mod_init(void)
{
    // Perform variable initialization for each device
    for (int lDevIdx = 0; lDevIdx < DEV_COUNT; lDevIdx++)
    {
        pr_devel(CSI_ISI_CLASS_NAME ": init device %d.\n", lDevIdx);

        mutex_init(&gCsiIsiDevs[lDevIdx].mLock);

        // store device index in each device so we know its position even if we only have device ptr
        gCsiIsiDevs[lDevIdx].mDeviceIdx = lDevIdx;
        csi_isi_CharDev_InitVars(&gCsiIsiDevs[lDevIdx].mCharFile);

        // parse device tree for hw information
        if (0 != csi_isi_Dt_UpdateDev(&gCsiIsiDevs[lDevIdx]))
        {
            pr_err(CSI_ISI_CLASS_NAME ": fail to update DTS info for device %d.\n", lDevIdx);
            return -1;
        }

        // enable clocks
        if (0 != csi_isi_Dt_ClkEnaAll(&gCsiIsiDevs[lDevIdx]))
        {
            pr_err(CSI_ISI_CLASS_NAME ": fail to start clocks for device %d.\n", lDevIdx);
            return -1;
        }

        pr_devel(CSI_ISI_CLASS_NAME ": init device %d done.\n", lDevIdx);
    }

    // register all devices with system
    for (int lDevIdx = 0; lDevIdx < DEV_COUNT; lDevIdx++)
    {
        pr_devel(CSI_ISI_CLASS_NAME ": prepare device %d.\n", lDevIdx);

        // perform device init based on its type and
        // create character file for it
        if (0 != RegisterDevice(&gCsiIsiDevs[lDevIdx]))
        {
            Cleanup();
            return -1;
        }

        pr_devel(CSI_ISI_CLASS_NAME ": preparation device %d done.\n", lDevIdx);
    }

    pr_info(CSI_ISI_CLASS_NAME ": driver registered successfully.\n");

    return 0;
}

static void __exit csi_isi_mod_exit(void)
{
    Cleanup();

    pr_info(CSI_ISI_CLASS_NAME ": driver removed sucessfully.\n");
}


module_init(csi_isi_mod_init);
module_exit(csi_isi_mod_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Proxy access to ISI + CSI drivers");
MODULE_AUTHOR("NXP");
MODULE_IMPORT_NS(DMA_BUF);

