/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_isi_ioctl_cmds.c
 * @brief Implements Ioctl command processing
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/printk.h>
#include <linux/device.h>
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h> // for shared DMA API (needs namespace import in .ko definitions)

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

/*==============================================================================
*                         LOCAL FUNCTION PROTOTYPES
==============================================================================*/

long csi_isi_Ioctl_command(struct file* apFile, unsigned int aCmd, unsigned long aArg);

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

/**
 * @brief Attaches to DMA buffer and read its backup storage location
 *
 * @param[in] aDmaBufFd - Shared DMA descriptor of the buffer. (exported from different module)
 * @param[out] apPhyAddr - pointer to mem to receive physical address of the buffer
 * @return 0 on success negative error otherwise
 */
static int Ioctl_ReadDmaBufInfo(int         aDmaBufFd,
                                uint64_t*   apPhyAddr)
{
    // Get buffer's control structure
    struct dma_buf* lDmaBufCtl = dma_buf_get(aDmaBufFd);
    if (IS_ERR(lDmaBufCtl))
    {
        pr_err(CSI_ISI_CLASS_NAME ": dma_buf_get fail %ld.\n", PTR_ERR(lDmaBufCtl));
        return -EBADF;
    }

    // Create virtual lDev and set its DMA mask
    struct device* lDev = kzalloc(sizeof(*lDev), GFP_KERNEL);

    dev_set_name(lDev, "imx95_get_dma_info");
    lDev->dma_mask = &lDev->coherent_dma_mask;

    int lRes = dma_set_mask_and_coherent(lDev, DMA_BIT_MASK(64));

    if (0 != lRes)
    {
        pr_err(CSI_ISI_CLASS_NAME ": dma_set_mask_and_coherent fail: %d.\n", lRes);
        dma_buf_put(lDmaBufCtl);
        return -EFAULT;
    }

    // connect the buffer to the new virtual device
    struct dma_buf_attachment* lBufConnection = dma_buf_attach(lDmaBufCtl, lDev);
    if (IS_ERR(lBufConnection))
    {
        pr_err(CSI_ISI_CLASS_NAME ": failed to connect lDev and DMA buffer %ld.\n", PTR_ERR(lBufConnection));
        kfree(lDev);
        dma_buf_put(lDmaBufCtl);
        return -ENXIO;
    }

    // map the backing storage of the buffer (segment table)
    struct sg_table* lSegmentTable = dma_buf_map_attachment( lBufConnection,
                                                            lBufConnection->dir);
    if (IS_ERR(lSegmentTable))
    {
        pr_err(CSI_ISI_CLASS_NAME ": failed to read buffer's segment table %ld.\n", PTR_ERR(lSegmentTable));
        dma_buf_detach(lDmaBufCtl, lBufConnection);
        kfree(lDev);
        dma_buf_put(lDmaBufCtl);
        return -EBUSY;
    }

    // we need the buffer to be continuous memory => only one segment
    if (lSegmentTable->nents != 1)
    {
        pr_err(CSI_ISI_CLASS_NAME ": DMA buffer have more than one segment!\n");
        dma_buf_detach(lDmaBufCtl, lBufConnection);
        kfree(lDev);
        dma_buf_put(lDmaBufCtl);
        return -E2BIG;
    }

    *apPhyAddr = sg_phys(lSegmentTable->sgl);

    dma_buf_detach(lDmaBufCtl, lBufConnection);
    kfree(lDev);
    dma_buf_put(lDmaBufCtl);

    return 0;
}

/**
 * @brief Handler for dma phy location query
 * 
 * @param aArg - dma handle
 * @return 0 on success or -Err on failure.
 */
static long Ioctl_cmd_GetDmaBufLocation(unsigned long aArg)
{
    uint64_t lFd;
    if (copy_from_user( &lFd,
                        (void*)aArg,
                        sizeof(uint64_t)))
    {
        pr_err(CSI_ISI_CLASS_NAME ": fail to read DMA descriptor.\n");
        return -EIO;
    }

    pr_devel(CSI_ISI_CLASS_NAME ": translating dma lFd:%llu...\n", lFd);

    uint64_t lPhyAddr = 0;

    long lRet = Ioctl_ReadDmaBufInfo(lFd,
                                    &lPhyAddr);
    if (0 != lRet)
    {
        pr_err(CSI_ISI_CLASS_NAME ": fail to tra DMA descriptor.\n");
        return lRet;
    }

    if (copy_to_user((void *)aArg, &lPhyAddr, sizeof(lPhyAddr)))
    {
        pr_err(CSI_ISI_CLASS_NAME ": fail to write resulting address.\n");
        return -EIO;
    }

    return 0;
}

/**
 * @brief Handler fot extracting device memory information
 * 
 * @param aArg pointer to user space csi_isi_GetDevMemInfo_t* query
 * @return 0 on success or -Err on failure. 
 */
static long Ioctl_cmd_GetDevMemInfo(unsigned long aArg)
{
    csi_isi_GetDevMemInfo_t lQuery;
    
    if (copy_from_user( &lQuery,
                        (csi_isi_GetDevMemInfo_t *)aArg,
                        sizeof(csi_isi_GetDevMemInfo_t)))
    {
        pr_err(CSI_ISI_CLASS_NAME ": Ioctl_cmd_GetDevMemInfo -> Fail to load querry.\n");
        return -EIO;
    }

    if (lQuery.HwId != 0)
    {
        pr_err(CSI_ISI_CLASS_NAME ": Ioctl_cmd_GetDevMemInfo -> bad HW id.\n");
        return -EINVAL;
    }

    if (lQuery.DevIdx >= DEV_COUNT)
    {
        pr_err(CSI_ISI_CLASS_NAME ": Ioctl_cmd_GetDevMemInfo -> bad dev id.\n");
        return -EINVAL;
    }

    lQuery.Start = gCsiIsiDevs[lQuery.DevIdx].mMemBlocks[lQuery.MemIdx].mStartPhyAddr;
    lQuery.Size  = gCsiIsiDevs[lQuery.DevIdx].mMemBlocks[lQuery.MemIdx].mMaxSize;

    memcpy( lQuery.mName,
            gCsiIsiDevs[lQuery.DevIdx].mName,
            sizeof(gCsiIsiDevs[lQuery.DevIdx].mName));

    if (copy_to_user(   (void *)aArg,
                        &lQuery,
                        sizeof(csi_isi_GetDevMemInfo_t)))
    {
        pr_err(CSI_ISI_CLASS_NAME ": Ioctl_cmd_GetFrameBufLoc -> fail to write results.\n");
        return -EIO;
    }

    return 0;
}


#include <asm-generic/cacheflush.h>
#include <asm/tlbflush.h>

extern void csi_isi_flush_dcache_range                 (void* pMemory, uint32_t size);
extern void csi_isi_invalidate_dcache_range            (void* pMemory, uint32_t size);
extern void csi_isi_flush_and_invalidate_dcache_range  (void* pMemory, uint32_t size);

/**
 * @brief Handler for invalidating/flushing A55 cache
 * 
 * @param aArg - pointer to user space  CacheFlushInvalidate_t* query
 * @return 0 on success or -Err on failure. 
 */
static int Ioctl_cmd_CacheFlushInvalidate(unsigned long aArg)
{
    csi_isi_CacheFlushInvalidate_t lCmd;

    if (copy_from_user( &lCmd,
                        (csi_isi_CacheFlushInvalidate_t *)aArg,
                        sizeof(csi_isi_CacheFlushInvalidate_t)))
    {
        pr_err(CSI_ISI_CLASS_NAME ": Ioctl_cmd_CacheFlushInvalidate -> fail to load command structure.\n");
        return -EIO;
    }

    switch (lCmd.Cmd)
    {
        case CSI_ISI_CMD_FLUSH:
            //pr_devel(CSI_ISI_CLASS_NAME ": Flushing whole cache.\n");
            flush_tlb_all();
            flush_cache_all();
            //pr_devel("         Done\n");
            return 0;

        case CSI_ISI_CMD_FLUSH_SPECIFIC:
            //pr_devel(CSI_ISI_CLASS_NAME ": Flushing specific region at %llx of size %lld.\n", lCmd.lVirtualAddress, lCmd.lSize);
            csi_isi_flush_dcache_range((void*)lCmd.lVirtualAddress,
                                        lCmd.lSize);
            //pr_devel("         Done\n");
            return 0;

        case CSI_ISI_CMD_INVALIDATE_SPECIFIC:
            //pr_devel(CSI_ISI_CLASS_NAME ": Invalidating specific region at %llx of size %lld.\n", lCmd.lVirtualAddress, lCmd.lSize);
            csi_isi_flush_dcache_range((void*)lCmd.lVirtualAddress,
                                        lCmd.lSize);
            //pr_devel("         Done\n");
            return 0;

        case CSI_ISI_CMD_FLUSHINVALIDATE_SPECIFIC:
            //pr_devel(CSI_ISI_CLASS_NAME ": Flushing and invalidating specific region at %llx of size %lld.\n", (uint64_t)lCmd.lVirtualAddress, lCmd.lSize);
            csi_isi_flush_dcache_range((void*)lCmd.lVirtualAddress,
                                        lCmd.lSize);
            //pr_devel("         Done\n");
            return 0;

        default:
            return -EINVAL;
    }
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
long csi_isi_Ioctl_command(struct file* apFile,
                        unsigned int aCmd,
                        unsigned long aArg)
{
    switch (aCmd)
    {
        case CSI_ISI_GET_DMABUF_PHY_LOCATION:
            return Ioctl_cmd_GetDmaBufLocation(aArg);

        case CSI_ISI_CACHE_FLUSH_INVALIDATE:
            return Ioctl_cmd_CacheFlushInvalidate(aArg);

        case CSI_ISI_GET_DEV_MEM_INFO:
            return Ioctl_cmd_GetDevMemInfo(aArg);

        default:
            pr_warn(CSI_ISI_CLASS_NAME ": unknown cmd: 0x%x.\n", aCmd);
            return -EINVAL;
    }
}