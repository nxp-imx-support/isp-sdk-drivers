/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  isi_dev.c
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
#include <linux/interrupt.h>
#include <asm/io.h>

#include "isi_dev.h"
#include "csi_isi_chardev.h"
#include "isi_reg.h" // ISI reg map & IRQs
/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

// class of device
#define ISI_CLASS_NAME "imx95_itec_isi"


/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

typedef struct
{
    /** @brief synchronisation queue for signalling MORE_DATA and MORE_SPACE on /dev/file_name */
    struct wait_queue_head  mEventQueue;
    /** @brief Flag for signalling normal IRQ (set on any normal-IRQ event) */
    bool                    mPollIn;
    /** @brief Device activation state. E.g. If irq is registered,..*/
    bool                    mActive;
    /** @brief Counter of how many times this device is opened */
    uint8_t                 mOpenCounter;
    /** @brief Device registers, mapped only for the purpose of disabling registers */
    isi_Regs_t*             mIsiRegs;
} DevDataIsi_t;

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/
/*==============================================================================
*                         LOCAL FUNCTION PROTOTYPES
==============================================================================*/

/**
 * @brief IRQ handler for ISIs
 *
 * @param aIrq id of IRQ - not used
 * @param apParam - parameters associated with this IRQ (pointer to device structure)
 * @return IRQ_HANDLED
 */
static irqreturn_t IsiIrqHandler(int aIrq, void* apParam);

/**
 * @brief Local variable initialization
 */
static int IsiDev_InitVars(csi_isi_Dev_t *apCsiIsiDev);

/**
 * @brief Activates given minor device. (registers IRQ, ...)
 *
 * @param apCsiIsiDev - Device control structure
 *
 * @details The device must already be registered before the activation. Activation generally
 *          happens when the device file is opened.
 *
 * @return 0 on success or negative error code.
 */
static int IsiDev_ActivateDev(csi_isi_Dev_t *apCsiIsiDev);

/**
 * @brief Deactivates given minor device. (unregisters IRQ, ...)
 *
 * @param apDev - Device control structure
 * @param apDevSpec - Device hw specification
 * @param aForceDeactivation - Allows to release hw resources even if the device file is still opened
 */
static void IsiDev_DeactivateDev(csi_isi_Dev_t* apCsiIsiDev, bool aForceDeactivation);

/**
 * @brief Cleanup (removal) of the device from system
 * 
 * @param apCsiIsiDev - target device
 */
static void IsiDev_Clean(csi_isi_Dev_t *apCsiIsiDev);

/**
 * @brief Device file io callback - activates the device.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return 0 on success. Negative error otherwise.
 */
static int DevFileOpen(struct inode* apInode, struct file* apFile);

/**
 * @brief Device file io callback - deactivates the device.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return 0 on success. Negative error otherwise.
 */
static int DevFileRelease(struct inode* apInode,struct file* apFile);

/**
 * @brief Device file io callback - polls device if ISR fired.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return lMask of waiting operations.
 */
static uint DevFilePoll(struct file* apFile, struct poll_table_struct* apPoolTbl);

/**
 * @brief Internal function for device registration
 * 
 * @param apCsiIsiDev - target device
 * @return 0 on success or -Err on failure.
 */
static int IsiDev_Init(csi_isi_Dev_t *apCsiIsiDev);

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

static irqreturn_t IsiIrqHandler(int aIrq,
                          void* apParam)
{
    csi_isi_Dev_t   *lDev        = apParam;
    DevDataIsi_t    *lDevData    = lDev->mDevData;

    // clear interrupt enable bit, to prevent IRQ re-entry, until client code process the IRQ
    // NOTE: unread data still persisting in buffer and keeping status bit set

    lDevData->mIsiRegs->CHNL_IER = 0x00000000; // disable all irq
    lDevData->mPollIn            = true;
    wake_up_interruptible(&lDevData->mEventQueue);

    return IRQ_HANDLED;
}

/******************************************************************************/
static int IsiDev_InitVars(csi_isi_Dev_t *apCsiIsiDev)
{
    DevDataIsi_t *lDevData = kmalloc(sizeof(DevDataIsi_t), GFP_KERNEL);

    apCsiIsiDev->mDevData = lDevData;

    if (NULL == apCsiIsiDev->mDevData)
    {
        pr_err(ISI_CLASS_NAME" : fail to allocate mu data structure.\n");
        return -1;
    }

    init_waitqueue_head(&lDevData->mEventQueue);
    lDevData->mPollIn       = false;
    lDevData->mActive       = false;
    lDevData->mOpenCounter  = 0;
    lDevData->mIsiRegs      = NULL;

    return 0;
}

/******************************************************************************/
static int IsiDev_ActivateDev(csi_isi_Dev_t *apCsiIsiDev)
{
    int lRes;

    if (apCsiIsiDev == NULL)
    {
        pr_err(ISI_CLASS_NAME ": IsiDev_ActivateDev - NULL ptr.\n");
        return -EINVAL;
    }

    pr_devel(ISI_CLASS_NAME ": IsiDev_ActivateDev %s.\n", apCsiIsiDev->mName);

    DevDataIsi_t *lDevData = (DevDataIsi_t *)apCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        return -ENOENT;
    }

    if (lDevData->mActive)
    {
        // already active, nothing to do
        return 0;
    }

    if (apCsiIsiDev->mIrqs[ISI_IRQ].mIrqId == 0)
    {
        pr_err(ISI_CLASS_NAME ": IsiDev_ActivateDev - ISI IRQ not specified!\n");
        return -ENOPKG;
    }

    /* map SRAM conteller's register so we can disable ECC IRQ until it is processed */
    lDevData->mIsiRegs = ioremap(   apCsiIsiDev->mMemBlocks[ISI_MEM_REGS].mStartPhyAddr, 
                                    apCsiIsiDev->mMemBlocks[ISI_MEM_REGS].mMaxSize);
    if (lDevData->mIsiRegs == NULL)
    {
        pr_err(ISI_CLASS_NAME ": mapping ISI regs failed.\n");
        return -EIO;
    }
    /* Turn off any pending IRQ */
    lDevData->mIsiRegs->CHNL_IER = 0x00000000;   /* Channel Interrupt Enable Register - disable interrupts */

    // register ECC IRQ
    lRes = request_irq( apCsiIsiDev->mIrqs[ISI_IRQ].mIrqId,
                        IsiIrqHandler,
                        IRQF_NO_SUSPEND,
                        apCsiIsiDev->mName,
                        apCsiIsiDev);
    if (lRes < 0)
    {
        iounmap(lDevData->mIsiRegs);
        lDevData->mIsiRegs = NULL;
        pr_err(ISI_CLASS_NAME ": Requesting ISI IRQ failed: %d\n", lRes);
        return -EIO;
    }

    lDevData->mActive = true;
    pr_devel(ISI_CLASS_NAME ": ISI IRQ %d registered for %s.\n", apCsiIsiDev->mIrqs[ISI_IRQ].mIrqId, apCsiIsiDev->mName);

    return 0;
}

/******************************************************************************/
static void IsiDev_DeactivateDev(   csi_isi_Dev_t*  apCsiIsiDev,
                                    bool            aForceDeactivation)
{
    pr_devel(ISI_CLASS_NAME ": Isi_DeactivateDev %s.\n", apCsiIsiDev->mName);

    if (apCsiIsiDev == NULL)
    {
        pr_err(ISI_CLASS_NAME ": Isi_DeactivateDev - NULL ptr.\n");
        return;
    }

    DevDataIsi_t *lDevData = apCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        pr_err(ISI_CLASS_NAME ": Isi_DeactivateDev -> lDevData is NULL.\n");
        return;
    }

    if (lDevData->mActive && (aForceDeactivation || lDevData->mOpenCounter == 0))
    {
        if (NULL == lDevData->mIsiRegs)
        {
            pr_warn(ISI_CLASS_NAME ": ISI regs not mapped, IRQ will not be disabled\n");
        }
        else
        {
            lDevData->mIsiRegs->CHNL_IER = 0x00000000;   /* Channel Interrupt Enable Register - disable interrupts */
        }

        // unregister IRQ for associated MU if any
        (void)free_irq(apCsiIsiDev->mIrqs[ISI_IRQ].mIrqId, apCsiIsiDev);
        pr_devel(ISI_CLASS_NAME ": IRQ released for %s \n", apCsiIsiDev->mName);

        lDevData->mPollIn = false;
        if (lDevData->mIsiRegs != NULL)
        {
            iounmap(lDevData->mIsiRegs);
            lDevData->mIsiRegs = NULL;
        }
        lDevData->mActive = false;
    }
    else
    {
        pr_devel(ISI_CLASS_NAME ": ISI %s still have open instances, no deactivation.\n", apCsiIsiDev->mName);
    }
}

/******************************************************************************/
static void IsiDev_Clean(csi_isi_Dev_t *apCsiIsiDev)
{
    DevDataIsi_t *lDevData = apCsiIsiDev->mDevData;

    if (lDevData != NULL)
    {
        if (lDevData->mActive)
        {
            IsiDev_DeactivateDev(apCsiIsiDev, true);
        }

        kfree(lDevData);
        apCsiIsiDev->mDevData = NULL;
    }

    if (apCsiIsiDev->mCharFile.mRegistered)
    {
        csi_isi_CharDev_Remove(apCsiIsiDev);
    }
}

/*****************************************************************************/
static int DevFileOpen( struct inode*   apInode,
                        struct file*    apFile)
{
    int lRet;
    csi_isi_Dev_t *lCsiIsiDev;

    if (0 != csi_isi_CharDev_Get(apFile, &lCsiIsiDev))
    {
        return -EINVAL;
    }

    pr_devel(ISI_CLASS_NAME ": DevFileOpen %s.\n", lCsiIsiDev->mName);

    if (0 != mutex_lock_interruptible(&lCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    DevDataIsi_t *lDevData = lCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        pr_err(ISI_CLASS_NAME ": ISI DevFileOpen and lDevData == NULL.\n");
        lRet = -1;
    }
    else if (0 != (lRet = IsiDev_ActivateDev(lCsiIsiDev)))
    {
        pr_err(ISI_CLASS_NAME ": ISI DevFileOpen - activation failed.\n");
        lRet = -1;
    }
    else
    {
        lDevData->mOpenCounter++;
        pr_info(ISI_CLASS_NAME ": ISI DevFileOpen -> device activated %s.\n", lCsiIsiDev->mName);
        lRet = 0;
    }

    mutex_unlock(&lCsiIsiDev->mLock);

    return lRet;
}

/*****************************************************************************/
static int DevFileRelease(  struct inode*   apInode,
                            struct file*    apFile)
{
    csi_isi_Dev_t *lCsiIsiDev;

    if (0 != csi_isi_CharDev_Get(apFile, &lCsiIsiDev))
    {
        return -EINVAL;
    }

    pr_devel(ISI_CLASS_NAME ": DevFileRelease %s.\n", lCsiIsiDev->mName);

    if (0 != mutex_lock_interruptible(&lCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    int lRet;
    DevDataIsi_t *lDevData = lCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        pr_err(ISI_CLASS_NAME ": ISI DevFileRelease and lDevData == NULL.\n");
        lRet = -1;
    }
    else if (lDevData->mOpenCounter < 0)
    {
        pr_warn(ISI_CLASS_NAME ": too many file releases.\n");
        lRet = -1;
    }
    else
    {
        lDevData->mOpenCounter--;
        IsiDev_DeactivateDev(lCsiIsiDev, false);
        lRet = 0;
    }

    mutex_unlock(&lCsiIsiDev->mLock);

    return lRet;
}

/******************************************************************************/
static uint DevFilePoll(struct file*                apFile,
                        struct poll_table_struct*   apPoolTbl)
{
    __poll_t lMask = 0;
    csi_isi_Dev_t *lCsiIsiDev;

    // pr_devel(ISI_CLASS_NAME ": DevFilePoll\n");

    if (0 != csi_isi_CharDev_Get(apFile, &lCsiIsiDev))
    {
        return -EINVAL;
    }

    DevDataIsi_t *lDevData = lCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        return POLLERR;
    }

    /** poll_wait() Documentation
     * This function is used in support of the poll device driver entry point. The intent is for a device driver to
     * put sync into the poll table immediately entering the device poll routine, then returning a bit lMask of events that
     * are currently ready. The kernel looks at the lMask of events to see if something it needs is ready, and
     * suspends the process if not. */
    poll_wait(apFile, &lDevData->mEventQueue, apPoolTbl);

    // pr_devel(ISI_CLASS_NAME ": DevFilePoll poll_wait done\n");           

    // POLLIN - This bit must be set if the device can be read without blocking.
    // POLLRDNORM - This bit must be set if “normal” data is available for reading. A readable device returns (POLLIN | POLLRDNORM).
    // POLLOUT - This bit is set in the return value if the device can be written to without blocking.
    // POLLWRNORM - This bit has the same meaning as POLLOUT, and sometimes it actually is the same number. A writable device returns (POLLOUT | POLLWRNORM).

    if (lDevData->mPollIn)
    {
        lDevData->mPollIn = false;
        lMask |= (POLLIN | POLLRDNORM);
    }

    return lMask;
}

/******************************************************************************/
static struct file_operations gFops = {
    .owner   = THIS_MODULE,
    .mmap    = csi_isi_CharDev_MemMap,
    .open    = DevFileOpen,
    .release = DevFileRelease,
    .poll    = DevFilePoll,
};

/******************************************************************************/
/**
 * @brief Internal function for device registration
 * 
 * @param apCsiIsiDev - target device
 * @return 0 on success or -Err on failure.
 */
static int IsiDev_Init(csi_isi_Dev_t *apCsiIsiDev)
{
    if (0 != IsiDev_InitVars(apCsiIsiDev))
    {
        return -1;
    }

    if (0 != csi_isi_CharDev_Add(apCsiIsiDev, &gFops))
    {
        pr_err(ISI_CLASS_NAME ": fail to create device file %s.\n", apCsiIsiDev->mName);
        return -1;
    }
    
    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

int isi_Dev_Reg(csi_isi_Dev_t *apCsiIsiDev)
{
    if (apCsiIsiDev == NULL)
    {
        pr_err(ISI_CLASS_NAME ": IsiDev_Register -> apCsiIsiDev NULL.\n");
        return -1;
    }

    if (apCsiIsiDev->mDevData != NULL)
    {
        pr_warn(ISI_CLASS_NAME ": IsiDev_Register -> Device already registered %s.\n", apCsiIsiDev->mName);
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    int lRet = IsiDev_Init(apCsiIsiDev);
    if (lRet != 0)
    {
        IsiDev_Clean(apCsiIsiDev);
    }

    mutex_unlock(&apCsiIsiDev->mLock);

    return 0;
}

/*****************************************************************************/

void isi_Dev_UnReg(csi_isi_Dev_t *apCsiIsiDev)
{
    if (apCsiIsiDev == NULL)
    {
        pr_err(ISI_CLASS_NAME ": IsiDev_Unregister -> apCsiIsiDev is NULL.\n");
        return;
    }

    if (0 != mutex_lock_interruptible(&apCsiIsiDev->mLock))
    {
        pr_err(ISI_CLASS_NAME ": IsiDev_Unregister -> Fail to lock mutex.\n");
        return;
    }

    IsiDev_Clean(apCsiIsiDev);

    mutex_unlock(&apCsiIsiDev->mLock);
}

/******************************************************************************/
/******************************************************************************/