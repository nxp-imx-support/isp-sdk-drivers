/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_dev_core.c
 * @brief Device file for operating core of cameramix IP
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/init.h> /* Needed for the macros */
#include <linux/fs.h>
#include <linux/moduleparam.h> // for parameter use
#include <linux/kmod.h> // for inter_module_xxx
#include <linux/platform_device.h>
#include <linux/mm.h> // mmap, VM_RESERVED
#include <linux/poll.h>
#include <linux/interrupt.h>
#include <linux/pm_runtime.h> /* Needed to enable/disable power domain */
#include <asm/io.h>

#include <asm-generic/cacheflush.h>
#include <asm/tlbflush.h>

#include "imx95_isp_devs.h"
#include "imx95_isp_chardev.h"
#include "imx95_isp_dev_isp.h"
#include "imx95_isp_dev_pipe.h"

#include "ismanager.h"
#include "timestamps.h"
#include "irq_handlers.h"
#include "comm.h"

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

typedef struct
{
    /** @brief Counter of how many times this device is opened (activated)*/
    uint8_t mOpenCounter;
    /**  @brief Device that was created by system via device tree node */
    struct platform_device *mDtDev;
    /** @brief mapped ISP registers */
    void *mIspMem[ISP_MEM_CNT];
} DevDataIsp_t;

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

static irqreturn_t IspIrqHandler(int aIrq, void* apParam)
{
    IspDev_t *Dev = (IspDev_t *) apParam;
    DevDataIsp_t *DevData = (DevDataIsp_t *) Dev->mDevData;

    DEBUG_PRINT("ISP IRQ handler entered\n");

    isp_irq_handler(0, DevData->mIspMem[ISP_MEM_REGS]);

    return IRQ_HANDLED;
}

static irqreturn_t eDmaIrqHandler(int aIrq, void* apParam)
{
    IspDev_t *Dev = apParam;
    DevDataIsp_t *DevData = (DevDataIsp_t *) Dev->mDevData;
    EDMA_TypeDef * edma = (EDMA_TypeDef *) DevData->mIspMem[ISP_MEM_EDMA];
    int channel = 2 * (aIrq - gIspDevs[ISPDEV_ISP].mIrqs[ISP_IRQ_EDMA_CH0].mIrqId);
    channel = (edma->INT_LOW >> (channel + 1U)) + channel;
    DEBUG_PRINT("CSR on channel (%d): 0x%08x\n", channel, edma->Channel[channel].CCSR);
    DEBUG_PRINT("ES on channel (%d): 0x%08x\n", channel, edma->Channel[channel].ES);
    edma_channel_handler(channel, DevData->mIspMem[ISP_MEM_EDMA]);

    return IRQ_HANDLED;
}

/**
 * @brief Local variable initialization
 */
static int InitVars(IspDev_t *apIspDev, struct platform_device *apDev)
{
    DevDataIsp_t *DevData = kmalloc(sizeof(DevDataIsp_t), GFP_KERNEL);
    apIspDev->mDevData = DevData;
    if (NULL == apIspDev->mDevData)
    {
        pr_err(ISP_CLASS_NAME": Fail to allocate core data structure\n");
        return -1;
    }

    DevData->mOpenCounter = 0;
    DevData->mDtDev = apDev;

    return 0;
}

/**
 * @brief Deactivates and unregisters all devices and performs cleanup
 */
static void Clean(IspDev_t *apIspDev)
{
    if (NULL == apIspDev)
    {
        pr_err(ISP_CLASS_NAME": Isp Cleanup - apIspDev is NULL!\n");
        return;
    }

    DevDataIsp_t *DevData = apIspDev->mDevData;

    if (NULL != DevData)
    {
        for (int i = 0; i < ISP_IRQ_CNT; i++)
        {
            pr_info(ISP_CLASS_NAME ": free irq %d.\n", apIspDev->mIrqs[i].mIrqId);
            (void)free_irq(apIspDev->mIrqs[i].mIrqId, apIspDev);
        }

        for (int i = 0; i < ISP_MEM_CNT; i++)
        {
            if (DevData->mIspMem[i] == NULL)
            {
                iounmap(DevData->mIspMem[i]);
                DevData->mIspMem[i] = NULL;
            }
        }
    }

    if (DevData != NULL)
    {
        kfree(DevData);
        apIspDev->mDevData = NULL;
    }

    if (apIspDev->mCharFile.mRegistered)
    {
        CharDev_Remove(apIspDev);
    }
}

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

    DevDataIsp_t *DevData = IspDev->mDevData;
    if (DevData == NULL)
    {
        pr_err(ISP_CLASS_NAME ": Core DevFileOpen and DevData == NULL\n");
        ret = -1;
    }
    else
    {
        DevData->mOpenCounter++;
        pr_info(ISP_CLASS_NAME ": Core DevFileOpen -> device activated %s\n", IspDev->mName);
        ret = 0;
    }

    mutex_unlock(&IspDev->mLock);

    return ret;
}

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
    DevDataIsp_t *DevData = IspDev->mDevData;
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
        ret = 0;
    }

    mutex_unlock(&IspDev->mLock);

    return ret;
}

static struct file_operations gFops = {
    .owner   = THIS_MODULE,
    .mmap    = Chardev_MemMap,
    .open    = DevFileOpen,
    .release = DevFileRelease,
};

uint8_t g_measurement_buffer[sizeof(struct timestamps) * NUMBER_OF_ISM_STAT_LINES] = {};

/**
 * @brief Internal function for device creation
 *
 * @param apIspDev target device
 * @param apDev platform device as given by DT probe
 * @return 0 on success or -Err on failure.
 */
static int Init(IspDev_t *apIspDev, struct platform_device *apDev)
{
    if (apIspDev->mIrqs[ISP_IRQ_STATS].mIrqId == 0)
    {
        pr_err(ISP_CLASS_NAME ": ISP stats IRQ not specified!\n");
        return -ENOPKG;
    }
    if (apIspDev->mIrqs[ISP_IRQ_EDMA_CH0].mIrqId == 0)
    {
        pr_err(ISP_CLASS_NAME ": ISP edma IRQ not specified!\n");
        return -ENOPKG;
    }

    if (0 != InitVars(apIspDev, apDev))
    {
        return -1;
    }

    DevDataIsp_t *DevData = apIspDev->mDevData;
    if (DevData == NULL)
    {
        pr_err(ISP_CLASS_NAME ": ISP Init -> DevData == NULL\n");
        return -1;
    }

    if (0 != CharDev_Add(apIspDev, &gFops))
    {
        pr_err(ISP_CLASS_NAME ": Fail to create device file-%s\n", apIspDev->mName);
        return -1;
    }


    /* map ISP related registers */
    // Note ioremap() maps physical address to kernel space virtual address. This range must be accessed via special function iowrite() and ioread().
    // ioremap() for x86 is a wrapper of ioremap_nocache() , as it is uncacheable by default
    for (int i = 0; i < ISP_MEM_CNT; i++)
    {
        DevData->mIspMem[i] = ioremap(apIspDev->mMemBlocks[i].mStartPhyAddr, apIspDev->mMemBlocks[i].mMaxSize);
        if (DevData->mIspMem[i] == NULL)
        {
            pr_err(ISP_CLASS_NAME ": mapping regs %d failed.\n", i);
            return -EIO;
        }
    }

    // register ISP STATS IRQ
    pr_info(ISP_CLASS_NAME ": requesting irq %d.\n", apIspDev->mIrqs[ISP_IRQ_STATS].mIrqId);
    int res = request_irq(apIspDev->mIrqs[ISP_IRQ_STATS].mIrqId, IspIrqHandler, IRQF_NO_SUSPEND, apIspDev->mName, apIspDev);
    if (res < 0)
    {
        pr_err(ISP_CLASS_NAME ": Requesting ISP IRQ failed: %d\n", res);
        return -EIO;
    }

    // register EDMA IRQs
    for (int i = ISP_IRQ_EDMA_CH0; i <= ISP_IRQ_EDMA_CH15; i++)
    {
        pr_info(ISP_CLASS_NAME ": requesting irq %d.\n", apIspDev->mIrqs[i].mIrqId);
        int res = request_irq(apIspDev->mIrqs[i].mIrqId, eDmaIrqHandler, IRQF_NO_SUSPEND, apIspDev->mName, apIspDev);
        if (res < 0)
        {
            pr_err(ISP_CLASS_NAME ": Requesting EDMA IRQ failed: %d\n", res);
            return -EIO;
        }
    }

    /*
        Setup clock for ISP subsystem
        Clock configuration of ISP Subdomain Manager is intentionally controlled
        outside the ISM library.
        The clock domain is considered as a separate resource/domain like IRQ's
        which are configured separately and not by the driver.
    */
    CAMERA_CSR_TypeDef * csr = (CAMERA_CSR_TypeDef *) DevData->mIspMem[ISP_MEM_CSR];
    uint32_t isp_cgc = csr->ISP_CGC;
    isp_cgc &= 0xFFFFFF0FU;  /* Clear ISP_CGC[ISP_ISP_clock:6] to disable ISP clock gating. Don't touch other bits! */
    csr->ISP_CGC = isp_cgc;

    /*
        Initialize ISP Subdomain Manager
    */
    ISM_init(
        (ISP_TypeDef *) DevData->mIspMem[ISP_MEM_REGS],
        (EDMA_TypeDef *) DevData->mIspMem[ISP_MEM_EDMA],
        NULL,
        g_measurement_buffer,
        sizeof(g_measurement_buffer),
        COMM_sendMessage
    );

    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

/**
 * @brief Register core device with the system
 *
 * @param apIspDev - local device structure to regiter
 * @param apDev - platform device as given by DT probe
 * @return 0 on success. Negative error otherwise.
 */
int IspDev_Register(IspDev_t *apIspDev, struct platform_device *apDev)
{
    if (apIspDev == NULL)
    {
        pr_err(ISP_CLASS_NAME ": IspDev_Register -> apIspDev NULL\n");
        return -1;
    }

    if (apIspDev->mDevData != NULL)
    {
        pr_warn(ISP_CLASS_NAME ": IspDev_Register -> Device already registered %s\n", apIspDev->mName);
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        return -ETXTBSY;
    }

    int ret = Init(apIspDev, apDev);
    if (ret != 0)
    {
        Clean(apIspDev);
    }

    mutex_unlock(&apIspDev->mLock);

    return ret;
}

/*****************************************************************************/

/**
 * @brief Unregisters all minor devices from the system
 */
void IspDev_Unregister(IspDev_t *apIspDev)
{
    if (apIspDev == NULL)
    {
        pr_err(ISP_CLASS_NAME ": IspDev_Unregister -> apIspDev is NULL\n");
        return;
    }

    if (0 != mutex_lock_interruptible(&apIspDev->mLock))
    {
        pr_err(ISP_CLASS_NAME ": IspDev_Unregister -> Fail to lock mutex\n");
        return;
    }

    Clean(apIspDev);

    mutex_unlock(&apIspDev->mLock);
}
