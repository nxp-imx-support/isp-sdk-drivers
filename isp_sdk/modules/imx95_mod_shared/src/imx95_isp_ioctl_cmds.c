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
#include <linux/printk.h>
#include <linux/device.h>
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h> // for shared DMA API (needs namespace import in .ko definitions)

#include "imx95_isp_ioctl.h"
#include "imx95_isp_dev_ioctl.h"
#include "imx95_isp_devs.h"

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
 * @brief Attaches to DMA buffer and read its backup storage location
 *
 * @param[in] aDmaBufFd - Shared DMA descriptor of the buffer. (exported from different module)
 * @param[out] apPhyAddr - pointer to mem to receive physical address of the buffer
 * @return 0 on success negative error otherwise
 */
static int Ioctl_ReadDmaBufInfo(int aDmaBufFd, uint64_t* apPhyAddr)
{
    // Get buffer's control structure
    struct dma_buf* DmaBufCtl = dma_buf_get(aDmaBufFd);
    if (IS_ERR(DmaBufCtl))
    {
        pr_err(ISP_CLASS_NAME ": dma_buf_get fail %ld\n", PTR_ERR(DmaBufCtl));
        return -EBADF;
    }

    // Create virtual dev and set its DMA mask
    struct device* dev = kzalloc(sizeof(*dev), GFP_KERNEL);
    dev_set_name(dev, "imx95_get_dma_info");
    dev->dma_mask = &dev->coherent_dma_mask;
    int res       = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(64));
    if (0 != res)
    {
        pr_err(ISP_CLASS_NAME ": dma_set_mask_and_coherent fail: %d\n", res);
        dma_buf_put(DmaBufCtl);
        return -EFAULT;
    }

    // connect the buffer to the new virtual device
    struct dma_buf_attachment* BufConnection = dma_buf_attach(DmaBufCtl, dev);
    if (IS_ERR(BufConnection))
    {
        pr_err(ISP_CLASS_NAME ": Failed to connect dev and DMA buffer %ld\n", PTR_ERR(BufConnection));
        kfree(dev);
        dma_buf_put(DmaBufCtl);
        return -ENXIO;
    }

    // map the backing storage of the buffer (segment table)
    struct sg_table* SegmentTable = dma_buf_map_attachment(BufConnection, BufConnection->dir);
    if (IS_ERR(SegmentTable))
    {
        pr_err(ISP_CLASS_NAME ": Failed to read buffer's segment table %ld\n", PTR_ERR(SegmentTable));
        dma_buf_detach(DmaBufCtl, BufConnection);
        kfree(dev);
        dma_buf_put(DmaBufCtl);
        return -EBUSY;
    }

    // we need the buffer to be continuous memory => only one segment
    if (SegmentTable->nents != 1)
    {
        pr_err(ISP_CLASS_NAME ": Dma buffer have more than one segment!\n");
        dma_buf_detach(DmaBufCtl, BufConnection);
        kfree(dev);
        dma_buf_put(DmaBufCtl);
        return -E2BIG;
    }

    *apPhyAddr = sg_phys(SegmentTable->sgl);

    dma_buf_detach(DmaBufCtl, BufConnection);
    kfree(dev);
    dma_buf_put(DmaBufCtl);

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
    uint64_t fd;
    if (copy_from_user(&fd, (void*)aArg, sizeof(uint64_t)))
    {
        pr_err(ISP_CLASS_NAME ": Fail to read DMA descriptor\n");
        return -EIO;
    }

    pr_devel(ISP_CLASS_NAME ": Translating dma fd:%llu...\n", fd);
    uint64_t phyaddr = 0;
    long ret = Ioctl_ReadDmaBufInfo(fd, &phyaddr);
    if (0 != ret)
    {
        pr_err(ISP_CLASS_NAME ": Fail to tra DMA descriptor\n");
        return ret;
    }

    if (copy_to_user((void *)aArg, &phyaddr, sizeof(phyaddr)))
    {
        pr_err(ISP_CLASS_NAME ": Fail to write resulting address\n");
        return -EIO;
    }

    return 0;
}

/**
 * @brief Handler for extracting device memory information
 * 
 * @param aArg pointer to user space GetDevMemInfo_t* query
 * @return 0 on success or -Err on failure. 
 */
static long Ioctl_cmd_GetDevMemInfo(unsigned long aArg)
{
    GetDevMemInfo_t Query;
    
    if (copy_from_user(&Query, (GetDevMemInfo_t *)aArg, sizeof(GetDevMemInfo_t)))
    {
        pr_err(ISP_CLASS_NAME ": Ioctl_cmd_GetDevMemInfo -> Fail to load querry\n");
        return -EIO;
    }

    if (Query.HwId != 0)
    {
        pr_err(ISP_CLASS_NAME ": Ioctl_cmd_GetDevMemInfo -> Bad Hw id.\n");
        return -EINVAL;
    }

    if (Query.DevIdx >= ISPDEV_COUNT)
    {
        pr_err(ISP_CLASS_NAME ": Ioctl_cmd_GetDevMemInfo -> Bad Dev id.\n");
        return -EINVAL;
    }

    Query.Start = gIspDevs[Query.DevIdx].mMemBlocks[Query.MemIdx].mStartPhyAddr;
    Query.Size = gIspDevs[Query.DevIdx].mMemBlocks[Query.MemIdx].mMaxSize;
    memcpy(Query.mName, gIspDevs[Query.DevIdx].mName, sizeof(gIspDevs[Query.DevIdx].mName));

    if (copy_to_user((void *)aArg,  &Query, sizeof(GetDevMemInfo_t)))
    {
        pr_err(ISP_CLASS_NAME ": Ioctl_cmd_GetFrameBufLoc -> Fail to write results\n");
        return -EIO;
    }

    return 0;
}

#include <asm-generic/cacheflush.h>
#include <asm/tlbflush.h>

extern void flush_dcache_range(void* pMemory, uint32_t size);
extern void invalidate_dcache_range(void* pMemory, uint32_t size);
extern void flush_and_invalidate_dcache_range(void* pMemory, uint32_t size);

/**
 * @brief Handler for invalidating/flushing A55 cache
 * 
 * @param aArg - pointer to user space  CacheFlushInvalidate_t* query
 * @return 0 on success or -Err on failure. 
 */
static int Ioctl_cmd_CacheFlushInvalidate(unsigned long aArg)
{
    CacheFlushInvalidate_t apCmd;
    
    if (copy_from_user(&apCmd, (CacheFlushInvalidate_t *)aArg, sizeof(CacheFlushInvalidate_t)))
    {
        pr_err(ISP_CLASS_NAME ": Ioctl_cmd_CacheFlushInvalidate -> Fail to load command structure\n");
        return -EIO;
    }

    switch (apCmd.Cmd)
    {
        case IMX95_ISP_CMD_FLUSH:
            //pr_devel(ISP_CLASS_NAME ": Flushing whole cache.\n");
            flush_tlb_all();
            flush_cache_all();
            //pr_devel("         Done\n");
            return 0;

        case IMX95_ISP_CMD_FLUSH_SPECIFIC:
            //pr_devel(ISP_CLASS_NAME ": Flushing specific region at %llx of size %lld.\n", apCmd.lVirtualAddress, apCmd.lSize);
            flush_dcache_range((void*)apCmd.lVirtualAddress, apCmd.lSize);
            //pr_devel("         Done\n");
            return 0;

        case IMX95_ISP_CMD_INVALIDATE_SPECIFIC:
            //pr_devel(ISP_CLASS_NAME ": Invalidating specific region at %llx of size %lld.\n", apCmd.lVirtualAddress, apCmd.lSize);
            invalidate_dcache_range((void*)apCmd.lVirtualAddress, apCmd.lSize);
            //pr_devel("         Done\n");
            return 0;

        case IMX95_ISP_CMD_FLUSHINVALIDATE_SPECIFIC:
            //pr_devel(ISP_CLASS_NAME ": Flushing and invalidating specific region at %llx of size %lld.\n", (uint64_t)apCmd.lVirtualAddress, apCmd.lSize);
            flush_and_invalidate_dcache_range((void*)apCmd.lVirtualAddress, apCmd.lSize);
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
long Ioctl_command(struct file* apFile, unsigned int aCmd, unsigned long aArg)
{
    switch (aCmd)
    {
        case GET_DMABUF_PHY_LOCATION:
            return Ioctl_cmd_GetDmaBufLocation(aArg);

        case CACHE_FLUSH_INVALIDATE:
            return Ioctl_cmd_CacheFlushInvalidate(aArg);

        case GET_DEV_MEM_INFO:
            return Ioctl_cmd_GetDevMemInfo(aArg);

        default:
            pr_warn(ISP_CLASS_NAME ": unknown cmd: 0x%x\n", aCmd);
            return -EINVAL;
    }
}

