/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_main.c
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
#include <linux/version.h> /* Needed for kernel version */

#include "imx95_isp_devs.h"
#include "imx95_isp_dev_isp.h"
#include "imx95_isp_dev_pipe.h"
#include "imx95_isp_dev_ioctl.h"
#include "imx95_isp_dt_parse.h"
#include "imx95_isp_chardev.h"


/**
 * @brief Registers given device based on its type
 *
 * @param apIspDev - target device
 * @param apDev - platform device as given by DT probe (only valid for core device type)
 * @return 0 on success or negative error code.
 */
static int RegisterDevice(IspDev_t *apIspDev, struct platform_device *apDev)
{
    switch (apIspDev->mType)
    {
        case ISPDEV_TYPE_ISP:
            return IspDev_Register(apIspDev, apDev);
        case ISPDEV_TYPE_PIPE:
            return PipeDev_Register(apIspDev);
        case ISPDEV_TYPE_IOCTL:
            return IoctlDev_Register(apIspDev);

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
static void UnRegisterDevice(IspDev_t *apDev)
{
    switch (apDev->mType)
    {
        case ISPDEV_TYPE_ISP:
            IspDev_Unregister(apDev);
            break;
        case ISPDEV_TYPE_PIPE:
            PipeDev_Unregister(apDev);
            break;
        case ISPDEV_TYPE_IOCTL:
            IoctlDev_Unregister(apDev);
            break;
    }
}

/**
 * @brief Removes all registered device and performs cleanup
 */
static void Cleanup(void)
{
    for (int DevIdx = 0; DevIdx < ISPDEV_COUNT; DevIdx++)
    {
        UnRegisterDevice(&gIspDevs[DevIdx]);
    }
    Chardev_UnRegisterClass();
}

/**
 * @brief Probe function for this driver
 *
 * @param pdev - platform device created over device tree node
 * @return 0 for succesful device init or negative error.
 */
static int imx95_isp_mod_probe(struct platform_device *pdev)
{
    pr_info(ISP_CLASS_NAME ": probe start\n");

    pm_runtime_enable(&pdev->dev);

    // Perform variable initialization for each device
    for (int DevIdx = 0; DevIdx < ISPDEV_COUNT; DevIdx++)
    {
        pr_devel(ISP_CLASS_NAME ": Init device %d\n", DevIdx);

        mutex_init(&gIspDevs[DevIdx].mLock);

        // store device index in each device so we know its position even if we only have device ptr
        gIspDevs[DevIdx].mDeviceIdx = DevIdx;
        Chadev_InitVars(&gIspDevs[DevIdx].mCharFile);

        // parse device tree for hw information
        if (0 != Dt_UpdateDev(&gIspDevs[DevIdx]))
        {
            pr_err(ISP_CLASS_NAME ": Fail to update DTS info for device %d\n", DevIdx);
            return -1;
        }

        pr_devel(ISP_CLASS_NAME ": Init device %d Done\n", DevIdx);
    }

    // register all devices with ystem
    for (int DevIdx = 0; DevIdx < ISPDEV_COUNT; DevIdx++)
    {
        pr_devel(ISP_CLASS_NAME ": Prep device %d\n", DevIdx);

        // perform device init based on its type and
        // create character file for it
        if (0 != RegisterDevice(&gIspDevs[DevIdx], pdev))
        {
            Cleanup();
            return -1;
        }

        pr_devel(ISP_CLASS_NAME ": Prep device %d Done\n", DevIdx);
    }

    pr_info(ISP_CLASS_NAME ": init finished\n");

    return 0;
}

/**
 * @brief Function called upon device removal.
 *
 * @param pdev - platform device created over device tree node
 */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 12, 0)
static void imx95_isp_mod_remove(struct platform_device *pdev)
#else
static int imx95_isp_mod_remove(struct platform_device *pdev)
#endif
{
    pr_info(ISP_CLASS_NAME ": starting cleanup\n");

    Cleanup();

    pm_runtime_disable(&pdev->dev);

    pr_info(ISP_CLASS_NAME ": cleanup finished\n");

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 12, 0)
    return 0;
#endif
}

static struct of_device_id imx95_isp_dt_ids[] = {
    {
        .compatible = "nxp,imx-ispsdk-core",
    },
    { /* sentinel */ }
};

static struct platform_driver imx95_isp_drv = {
    .probe = imx95_isp_mod_probe,
    .remove = imx95_isp_mod_remove,
    .driver = {
        .name = "IMX95 ISP driver",
        .owner = THIS_MODULE,
        .of_match_table = imx95_isp_dt_ids
    }
};

/**
 * @brief module initialization function
 *
 * @return 0 for successful driver registration
 */
static int __init imx95_isp_mod_init(void)
{
    if (0 != platform_driver_register(&imx95_isp_drv))
    {
        pr_err(ISP_CLASS_NAME ": Driver registeration failed.\n");
        return -1;
    }

    pr_info(ISP_CLASS_NAME ": Driver registered sucessfully.\n");
    return 0;
}

static void __exit imx95_isp_mod_exit(void)
{
    platform_driver_unregister(&imx95_isp_drv);

    pr_info(ISP_CLASS_NAME ": Driver removed sucessfully.\n");
}




module_init(imx95_isp_mod_init);
module_exit(imx95_isp_mod_exit);

MODULE_DEVICE_TABLE(of, imx95_isp_dt_ids);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Proxy access to i.mx95 Camera mix");
MODULE_AUTHOR("NXP");
MODULE_IMPORT_NS(DMA_BUF);
