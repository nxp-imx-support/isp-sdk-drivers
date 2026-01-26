/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_dev.c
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

#include "csi_dev.h"
#include "csi_isi_chardev.h"

#define __IO volatile
#define __I volatile
#define __O volatile
#include "csi_reg.h" // CSI reg map & IRQs
/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/
// class of device
#define CSI_CLASS_NAME "imx95_itec_csi"
#define     CSI_CLEAR_REGISTER  0x00000000  /* value to clear whole register */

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
    mipi_csi0_Regs_t*       mMipiCsi0Regs;
    mipi_csi0_Regs_t*       mMipiCsi1Regs;
    phy_csr_Regs_t*         mPhyCsrRegs;
    camera_csr_Regs_t*      mCamCsrRegs;
    csi_combo_dsi_Regs_t* mComboDsiRegs;
    dsi_csr_Regs_t* mDsiCsrRegs;
} DevDataCsi_t;

/**
 * @brief List of memory blocks in CSI device (indexes)
 */
typedef enum
{
    /** @brief Core registers of CAMERA CSR block */
    CSI_CAM_CSR_REGS,
    /** @brief Core registers of COMBO PHY CSR + MIPI TX PHY CSR block */
    CSI_PHY_CSR_REGS,
    /** @brief Core registers of MIPI CSI 0 block */
    CSI_MIPI_CSI0_REGS,
    /** @brief Core registers of MIPI CSI 1 block */
    CSI_MIPI_CSI1_REGS,
    /** @brief Core registers of MIPI CSI 1 block */
    DSI_CSI1_REGS,
    /** @brief DISPLAY_MASTER_CSR register */
    DSI_CSR,
} csi_MemIdx_t;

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
 * @brief IRQ handler for CSIs
 *
 * @param aIrq id of IRQ - not used
 * @param apParam - parameters associated with this IRQ (pointer to device structure)
 * @return IRQ_HANDLED
 */
irqreturn_t CsiIrqHandler(int aIrq, void* apParam);

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

irqreturn_t CsiIrqHandler(int aIrq,
                          void* apParam)
{
    csi_isi_Dev_t*  lDev        = apParam;
    DevDataCsi_t*   lDevData    = lDev->mDevData;
      
    if (!lDevData->mPollIn)
    {
        lDevData->mPollIn = true;

        // clear interrupt enable bit, to prevent IRQ re-entry, until client code proceses the IRQ
        // NOTE: unread data still persisting in bufer (and keeping status bit set) are acting as flow control
        // FW will not send more data, and if data read, FW gets immediate IRQ

        /* Turn off any pending IRQ via related CSI registers */

        lDevData->mMipiCsi0Regs->INT_MSK_BNDRY_FRAME_FATAL = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_CRC_FRAME_FATAL = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_DATA_ID = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_ECC_CORRECTED = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_LINE = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_PHY = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_PHY_FATAL = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_PKT_FATAL = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_PLD_CRC_FATAL = CSI_CLEAR_REGISTER;
        lDevData->mMipiCsi0Regs->INT_MSK_SEQ_FRAME_FATAL = CSI_CLEAR_REGISTER;

        pr_devel(CSI_CLASS_NAME " CSI IRQ %d\n", aIrq);

        if (!lDevData->mActive)
        {
            return IRQ_HANDLED;
        }

        wake_up_interruptible(&lDevData->mEventQueue);
    }

    return IRQ_HANDLED;
}

/**
 * @brief Local variable initialization
 */
static int CsiDev_InitVars(csi_isi_Dev_t *apCsiIsiDev)
{
    DevDataCsi_t *lDevData = kmalloc(sizeof(DevDataCsi_t),
                                    GFP_KERNEL);

    apCsiIsiDev->mDevData = lDevData;

    if (NULL == apCsiIsiDev->mDevData)
    {
        pr_err(CSI_CLASS_NAME": fail to allocate CSI data structure.\n");
        return -1;
    }

    init_waitqueue_head(&lDevData->mEventQueue);
    lDevData->mPollIn = false;
    lDevData->mActive = false;
    lDevData->mMipiCsi0Regs      = NULL;
    lDevData->mMipiCsi1Regs      = NULL;
    lDevData->mPhyCsrRegs        = NULL;
    lDevData->mCamCsrRegs        = NULL;
    lDevData->mComboDsiRegs        = NULL;
    lDevData->mDsiCsrRegs          = NULL;
    lDevData->mOpenCounter = 0;

    return 0;
}

/*******************************************************************************/
/**
 * @brief Unamp given device registers.
 *
 * @param apCsiIsiDev - Device control structure
 *
 * @return 0 on success or negative error code.
 */
static int CsiDev_UnMap(DevDataCsi_t* lDevData)
{
    if (lDevData == NULL)
    {
        return -ENOENT;
    }

    /* cleanup when mapping failed */
    if (lDevData->mCamCsrRegs != NULL)
    {
        iounmap(lDevData->mCamCsrRegs);
        lDevData->mCamCsrRegs = NULL;
    }
    if (lDevData->mMipiCsi0Regs != NULL)
    {
        iounmap(lDevData->mMipiCsi0Regs);
        lDevData->mMipiCsi0Regs = NULL;
    }
    if (lDevData->mMipiCsi1Regs != NULL)
    {
        iounmap(lDevData->mMipiCsi1Regs);
        lDevData->mMipiCsi1Regs = NULL;
    }
    if (lDevData->mPhyCsrRegs != NULL)
    {
        iounmap(lDevData->mPhyCsrRegs);
        lDevData->mPhyCsrRegs = NULL;
    }
    if (lDevData->mComboDsiRegs != NULL)
    {
        iounmap(lDevData->mComboDsiRegs);
        lDevData->mComboDsiRegs = NULL;
    }
    if (lDevData->mDsiCsrRegs != NULL)
    {
        iounmap(lDevData->mDsiCsrRegs);
        lDevData->mDsiCsrRegs = NULL;
    }

    return 0;
}

/*******************************************************************************/

/**
 * @brief Activates given minor device. (registers IRQ, ...)
 *
 * @param apCsiIsiDev - Device control structure
 *
 * @details The device must already be registered before the activation. Activation generally
 *      happens when the device file is opened.
 *
 * @return 0 on success or negative error code.
 */
static int CsiDev_ActivateDev(csi_isi_Dev_t* apCsiIsiDev)
{
    if (apCsiIsiDev == NULL)
    {
        pr_err(CSI_CLASS_NAME ": CsiDev_ActivateDev - NULL ptr.\n");
        return -EINVAL;
    }

    pr_devel(CSI_CLASS_NAME ": CsiDev_ActivateDev %s.\n", apCsiIsiDev->mName);

    DevDataCsi_t *lDevData = (DevDataCsi_t *)apCsiIsiDev->mDevData;

    if (lDevData == NULL)
    {
        return -ENOENT;
    }

    if (lDevData->mActive)
    {
        // already active, nothing to do
        return 0;
    }

    /* map registers so we can disable IRQ until it is processed */
    lDevData->mCamCsrRegs   = ioremap(apCsiIsiDev->mMemBlocks[CSI_CAM_CSR_REGS].mStartPhyAddr,
                                    apCsiIsiDev->mMemBlocks[CSI_CAM_CSR_REGS].mMaxSize);
    lDevData->mPhyCsrRegs   = ioremap(apCsiIsiDev->mMemBlocks[CSI_PHY_CSR_REGS].mStartPhyAddr,
                                    apCsiIsiDev->mMemBlocks[CSI_PHY_CSR_REGS].mMaxSize);
    lDevData->mMipiCsi0Regs = ioremap(apCsiIsiDev->mMemBlocks[CSI_MIPI_CSI0_REGS].mStartPhyAddr,
                                      apCsiIsiDev->mMemBlocks[CSI_MIPI_CSI0_REGS].mMaxSize);
    lDevData->mMipiCsi1Regs = ioremap(apCsiIsiDev->mMemBlocks[CSI_MIPI_CSI1_REGS].mStartPhyAddr,
                                      apCsiIsiDev->mMemBlocks[CSI_MIPI_CSI1_REGS].mMaxSize);
    lDevData->mComboDsiRegs = ioremap(apCsiIsiDev->mMemBlocks[DSI_CSI1_REGS].mStartPhyAddr,
                                      apCsiIsiDev->mMemBlocks[DSI_CSI1_REGS].mMaxSize);
    lDevData->mDsiCsrRegs   = ioremap(apCsiIsiDev->mMemBlocks[DSI_CSR].mStartPhyAddr,
                                    apCsiIsiDev->mMemBlocks[DSI_CSR].mMaxSize);

    if ((lDevData->mCamCsrRegs == NULL) || (lDevData->mPhyCsrRegs == NULL) || (lDevData->mMipiCsi0Regs == NULL)
        || (lDevData->mMipiCsi1Regs == NULL) || (lDevData->mDsiCsrRegs == NULL))
    {
        pr_err(CSI_CLASS_NAME ": mapping CSI regs failed.\n");

        CsiDev_UnMap(lDevData);

        return -EIO;
    }

    /* Turn off any pending IRQ via related CSI registers */
    if (apCsiIsiDev->mIrqs != NULL)
    {
        int lIdx = 0;
        while (*apCsiIsiDev->mIrqs[lIdx].mCompatible != 0 && *apCsiIsiDev->mIrqs[lIdx].mFullName != 0)
        {
            int irq = apCsiIsiDev->mIrqs[lIdx].mIrqId;

            int res = request_irq(irq,
                                  CsiIrqHandler,
                                  IRQF_NO_SUSPEND,
                                  apCsiIsiDev->mName,
                                  apCsiIsiDev);
            if (res < 0)
            {
                CsiDev_UnMap(lDevData);

                pr_err(CSI_CLASS_NAME ": Requesting CSI IRQ %d failed with code %d\n", irq, res);
                return -EIO;
            }

            pr_devel(CSI_CLASS_NAME ": CSI registered IRQ %d for %s.\n", irq, apCsiIsiDev->mName);
            lIdx++;
        }
    }

    lDevData->mActive = true;

    pr_devel(CSI_CLASS_NAME ": All CSI IRQ registred for %s \n", apCsiIsiDev->mName);

    return 0;
}

/**
 * @brief Deactivates given minor device. (unregisters IRQ, ...)
 *
 * @param apDev - Device control structure
 * @param apDevSpec - Device hw specification
 * @param aForceDeactivation - Allows to release hw resources even if the device file is still opened
 */
static void CsiDev_DeactivateDev(   csi_isi_Dev_t*  apCsiIsiDev,
                                    bool            aForceDeactivation)
{
    pr_devel(CSI_CLASS_NAME ": CsiDev_DeactivateDev %s.\n", apCsiIsiDev->mName);

    if (apCsiIsiDev == NULL)
    {
        pr_err(CSI_CLASS_NAME ": Csi_DeactivateDev - NULL ptr.\n");
        return;
    }

    DevDataCsi_t *lDevData = apCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        pr_err(CSI_CLASS_NAME ": Csi_DeactivateDev -> lDevData is NULL.\n");
        return;
    }

    if  (lDevData->mActive &&
        (aForceDeactivation || lDevData->mOpenCounter == 0))
    {
        // unregister IRQ for associated CSI if any
        if (apCsiIsiDev->mIrqs != NULL)
        {
            int lIdx = 0;
            while (*apCsiIsiDev->mIrqs[lIdx].mCompatible != 0 && *apCsiIsiDev->mIrqs[lIdx].mFullName != 0)
            {
                int irq = apCsiIsiDev->mIrqs[lIdx].mIrqId;

                (void)free_irq(irq,
                               apCsiIsiDev);

                pr_devel(CSI_CLASS_NAME ": CSI IRQ %d released for %s\n", irq, apCsiIsiDev->mName);
                lIdx++;
            }
        }

        lDevData->mPollIn = false;

        CsiDev_UnMap(lDevData);
    }
    else
    {
        pr_devel(   CSI_CLASS_NAME ": Csi %s still have open instances, no deactivation.\n",
                    apCsiIsiDev->mName);
    }

    lDevData->mActive = false;

    pr_devel(CSI_CLASS_NAME ": CsiDev_DeactivateDev closed %s.\n", apCsiIsiDev->mName);
}

/**
 * @brief Cleanup (removal) of the device from system
 * 
 * @param apCsiIsiDev - target device
 */
static void CsiDev_Clean(csi_isi_Dev_t *apCsiIsiDev)
{
    DevDataCsi_t *lDevData = apCsiIsiDev->mDevData;
    
    if (lDevData != NULL)
    {
        if (lDevData->mActive)
        {
            CsiDev_DeactivateDev(   apCsiIsiDev,
                                    true);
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

/**
 * @brief Device file io callback - activates the device.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return 0 on success. Negative error otherwise.
 */
static int DevFileOpen( struct inode*   apInode,
                        struct file*    apFile)
{
    int lRet;
    csi_isi_Dev_t *lCsiIsiDev;

    if (0 != csi_isi_CharDev_Get(apFile, &lCsiIsiDev))
    {
        return -EINVAL;
    }

    pr_devel(CSI_CLASS_NAME ": DevFileOpen %s.\n", lCsiIsiDev->mName);

    if (0 != mutex_lock_interruptible(&lCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    DevDataCsi_t *lDevData = lCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        pr_err(CSI_CLASS_NAME ": Csi DevFileOpen and DevData == NULL.\n");
        lRet = -1;
    }
    else if (0 != (lRet = CsiDev_ActivateDev(lCsiIsiDev)))
    {
        pr_err(CSI_CLASS_NAME ": Csi DevFileOpen - activation failed.\n");
        lRet = -1;
    }
    else
    {
        lDevData->mOpenCounter++;
        pr_info(CSI_CLASS_NAME ": Csi DevFileOpen -> device activated %s.\n", lCsiIsiDev->mName);
        lRet = 0;
    }

    mutex_unlock(&lCsiIsiDev->mLock);

    return lRet;
}

/*****************************************************************************/

/**
 * @brief Device file io callback - deactivates the device.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return 0 on success. Negative error otherwise.
 */
static int DevFileRelease(  struct inode*   apInode,
                            struct file*    apFile)
{
    csi_isi_Dev_t *lCsiIsiDev;

    pr_devel(CSI_CLASS_NAME ": CSI DevFileRelease\n");

    if (0 != csi_isi_CharDev_Get(apFile, &lCsiIsiDev))
    {
        return -EINVAL;
    }

    if (0 != mutex_lock_interruptible(&lCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    int lRet;
    DevDataCsi_t *lDevData = lCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        pr_err(CSI_CLASS_NAME ": Csi DevFileRelease and DevData == NULL.\n");
        lRet = -1;
    }
    else if (lDevData->mOpenCounter < 0)
    {
        pr_warn(CSI_CLASS_NAME ": Too many file releases.\n");
        lRet = -1;
    }
    else
    {
        lDevData->mOpenCounter--;
        CsiDev_DeactivateDev(lCsiIsiDev, false);
        lRet = 0;
    }

    mutex_unlock(&lCsiIsiDev->mLock);

    return lRet;
}

/**
 * @brief Device file io callback - polls device if ISR fired.
 *
 * @param apInode - not used
 * @param apFile - file associated with the device
 * @return mask of waiting operations.
 */
static uint DevFilePoll(struct file*                apFile,
                        struct poll_table_struct*   apPoolTbl)
{
    __poll_t lMask = 0;
    csi_isi_Dev_t *lCsiIsiDev;

    // pr_devel(CSI_CLASS_NAME ": DevFilePoll\n");

    if (0 != csi_isi_CharDev_Get(apFile, &lCsiIsiDev))
    {
        return -EINVAL;
    }

    DevDataCsi_t *lDevData = lCsiIsiDev->mDevData;
    if (lDevData == NULL)
    {
        return POLLERR;
    }

    /** poll_wait() Documentation
     * This function is used in support of the poll device driver entry point. The intent is for a device driver to
     * put sync into the poll table immediately entering the device poll routine, then returning a bit mask of events that
     * are currently ready. The kernel looks at the mask of events to see if something it needs is ready, and
     * suspends the process if not. */
    poll_wait(  apFile,
                &lDevData->mEventQueue,
                apPoolTbl);

    // pr_devel(CSI_CLASS_NAME ": DevFilePoll poll_wait done\n");            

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

static struct file_operations gFops = {
    .owner   = THIS_MODULE,
    .mmap    = csi_isi_CharDev_MemMap,
    .open    = DevFileOpen,
    .release = DevFileRelease,
    .poll    = DevFilePoll,
};

/**
 * @brief Internal function for device registration
 * 
 * @param apCsiIsiDev - target device
 * @return 0 on success or -Err on failure.
 */
static int CsiDev_Init(csi_isi_Dev_t *apCsiIsiDev)
{
    if (0 != CsiDev_InitVars(apCsiIsiDev))
    {
        return -1;
    }

    if (0 != csi_isi_CharDev_Add(apCsiIsiDev, &gFops))
    {
        pr_err(CSI_CLASS_NAME ": Fail to create device file %s.\n", apCsiIsiDev->mName);
        return -1;
    }
    
    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

int csi_Dev_Reg(csi_isi_Dev_t *apCsiIsiDev)
{
    if (apCsiIsiDev == NULL)
    {
        pr_err(CSI_CLASS_NAME ": CsiDev_Register -> apCsiIsiDev NULL.\n");
        return -1;
    }

    if (apCsiIsiDev->mDevData != NULL)
    {
        pr_warn(CSI_CLASS_NAME ": CsiDev_Register -> Device already registered %s.\n", apCsiIsiDev->mName);
        return -1;
    }

    if (0 != mutex_lock_interruptible(&apCsiIsiDev->mLock))
    {
        return -ETXTBSY;
    }

    int lRet = CsiDev_Init(apCsiIsiDev);
    if (lRet != 0)
    {
        CsiDev_Clean(apCsiIsiDev);
    }

    mutex_unlock(&apCsiIsiDev->mLock);

    return 0;
}

/*****************************************************************************/

void csi_Dev_UnReg(csi_isi_Dev_t *apCsiIsiDev)
{
    if (apCsiIsiDev == NULL)
    {
        pr_err(CSI_CLASS_NAME ": CsiDev_Unregister -> apCsiIsiDev is NULL.\n");
        return;
    }

    if (0 != mutex_lock_interruptible(&apCsiIsiDev->mLock))
    {
        pr_err(CSI_CLASS_NAME ": CsiDev_Unregister -> Fail to lock mutex.\n");
        return;
    }

    CsiDev_Clean(apCsiIsiDev);

    mutex_unlock(&apCsiIsiDev->mLock);
}