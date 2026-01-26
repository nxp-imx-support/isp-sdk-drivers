/*******************************************************************************
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_chardev.c
 * @brief Charcter device files mangment (/dev/xxxx)
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/printk.h>
#include <linux/cdev.h> // Char device structure
#include <linux/mm.h> // mmap, VM_RESERVED
#include <linux/io.h> // for readl() and ioremap()

#include "imx95_isp_devs.h"
#include "imx95_isp_chardev.h"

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

/** @brief Major device number (for the root device) */
static dev_t gMajorDevNo = 0;
/** @brief driver class */
static struct class* gDriverClass = NULL;
/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

/**
 * @brief Registers drive class with the system
 * 
 * @return 0 on success or negative error
 * 
 * @details all files share the same driver class. During cleanup, a call to
 * Chardev_UnRegisterClass() should be made before exiting.
 */
static int Chardev_RegisterClass(void)
{
    if (gDriverClass != NULL)
    {
        // this is ok, we just reuse already registered class
        pr_devel(ISP_CLASS_NAME ": Device class already registered .\n");
        return 0;
    }

    // allocate minor numbers for given all devices
    // NOTEs:
    // - device's minor number is the same as its index in gIspDevs[]
    // - major number allocated dynamically and returned within output variable gMajorDevNo
    if (0 != alloc_chrdev_region(&gMajorDevNo, 0, ISPDEV_COUNT, ISP_CLASS_NAME))
    {
        pr_err(ISP_CLASS_NAME ": Device class number allocation failed.\n");
        return -EBADF;
    }

    // create device class
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    if (IS_ERR(gDriverClass = class_create(ISP_CLASS_NAME)))
#else
    if (IS_ERR(gDriverClass = class_create(THIS_MODULE, ISP_CLASS_NAME)))
#endif
    {
        gDriverClass = NULL;
        pr_err(ISP_CLASS_NAME ": Device class creation failed.\n");
        return -EFAULT;
    }

    return 0;
}

/**
 * @brief Removes target device file from system
 * 
 * @param apIspDev - target device
 */
static void Chardev_Deinit(IspDev_t *apIspDev)
{
    if (apIspDev->mCharFile.mRegistered)
    {
        cdev_del(&apIspDev->mCharFile.mCdev);
        apIspDev->mCharFile.mRegistered = false;
    }
    if (apIspDev->mCharFile.mdev != NULL)
    {
        device_destroy(gDriverClass, apIspDev->mCharFile.mMinorDevNo);
        apIspDev->mCharFile.mdev = NULL;
    }

}

/**
 * @brief Registers device file with the system
 * 
 * @param apIspDev - target device
 * @param apFops - file operation callbacks
 * 
 * @return 0 on success negative error otherwise 
 */
static int Chardev_Init(IspDev_t *apIspDev, struct file_operations *apFops)
{
    int MajorDevId;
    int ret;

    if (apIspDev->mCharFile.mRegistered)
    {
        pr_err(ISP_CLASS_NAME ": device already registered.\n");
        return -EEXIST;
    }

    // register driver clas if not already regitered
    ret = Chardev_RegisterClass();
    if (0 != ret)
    {
        return ret;
    }

    // compute device number 
    // -> combination of fixed Major device number and device index (minor number)
    MajorDevId = MAJOR(gMajorDevNo);
    apIspDev->mCharFile.mMinorDevNo = MKDEV(MajorDevId, apIspDev->mDeviceIdx);

    // initialize the new device
    struct cdev *lpCdev = &apIspDev->mCharFile.mCdev;
    cdev_init(lpCdev, apFops);
    lpCdev->owner = THIS_MODULE;
    lpCdev->dev   = apIspDev->mCharFile.mMinorDevNo;

    // add device to the system (from this point onwards the device can be used)
    if (cdev_add(lpCdev, lpCdev->dev, 1))
    {
        pr_err(ISP_CLASS_NAME ": device registration failed.\n");
        return -ENODEV;
    } // if device registration failed
    else
    {
        apIspDev->mCharFile.mRegistered = true;
    }

    // create the actual character device
    apIspDev->mCharFile.mdev = device_create(gDriverClass, NULL, lpCdev->dev, NULL, apIspDev->mName);
    if (IS_ERR(apIspDev->mCharFile.mdev))
    {
        apIspDev->mCharFile.mdev = NULL;
        pr_err(ISP_CLASS_NAME ": driver device creation failed.\n");
        Chardev_Deinit(apIspDev);
        return -ENXIO;
    }

    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/

void Chadev_InitVars(CharDevData_t *apChardev)
{
    apChardev->mdev = NULL;
    apChardev->mRegistered = false;
}

int CharDev_Add(IspDev_t *apIspDev, struct file_operations *apFops)
{
    pr_devel(ISP_CLASS_NAME ": initializing device file %s\n", apIspDev->mName);
    int ret = Chardev_Init(apIspDev, apFops);
    if (ret != 0)
    {
        pr_err(ISP_CLASS_NAME ": /dev/%s not registered.\n", apIspDev->mName);
    }
    else
    {
        pr_info(ISP_CLASS_NAME ": /dev/%s registered under major id: %u\n", apIspDev->mName, MAJOR(gMajorDevNo));
    }

    return ret;
}

void CharDev_Remove(IspDev_t *apIspDev)
{
    // *** initialize device file ***
    pr_devel(ISP_CLASS_NAME ": Removing ioctl device file /dev/%s...\n", apIspDev->mName);

    Chardev_Deinit(apIspDev);

    // *** initialize device file ***
    pr_devel(ISP_CLASS_NAME ": device file removed /dev/%s.\n", apIspDev->mName);
}

void Chardev_UnRegisterClass(void)
{
    if (gDriverClass != NULL)
    {
        class_destroy(gDriverClass);
        gDriverClass = NULL;
    }

    if (gMajorDevNo != 0)
    {
        unregister_chrdev_region(gMajorDevNo, ISPDEV_COUNT);
        gMajorDevNo = 0;
    }
}

int Chardev_GetIspDev(struct file* apFile, IspDev_t** apDev)
{
    int MinorDevIdx = MINOR(apFile->f_inode->i_cdev->dev);
    if (0 > MinorDevIdx || MinorDevIdx >= ISPDEV_COUNT)
    {
        return -1;
    }

    if (apDev != NULL)
    {
        *apDev = &gIspDevs[MinorDevIdx];
    }

    return 0;
}

static int DbgAccessToRegs(struct vm_area_struct *vma, unsigned long addr, void *buf, int len, int write)
{
    uint8_t *src, *dst;
    int offset = (addr) - vma->vm_start;

    // TODO problem: the actual read works, problem is reading gaps between registers ...
    // ... so called RESERVED memory. Reading cammix RESERVED memory generate bus error that 
    // is then interpreted by CPU as "synchronous external ABORT" that I don't know how to ignore her
    // As creating map of readable registers is to mach too bother with, I leave this read diabled except
    // for reading 4bytes -> there is high chance that it is attempt to read a single register with correct address
    if (len != 4)
    {
        return -EINVAL;
    }

    if (write)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToRegs - write attempt \n");
        return -EINVAL;
    }
    if (vma->vm_private_data == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToRegs - vma->vm_private_data NULL\n");
        return -EINVAL;
    }


    DtMemBlock_t *MemBlock = vma->vm_private_data;
    if (MemBlock == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToRegs - MemBlock NULL\n");
        return -EINVAL;
    }

    void __iomem *regs = ioremap(MemBlock->mStartPhyAddr, MemBlock->mMaxSize);
    if (regs == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToRegs - ioremap fail\n");
        return -EACCES;
    }

    if (write)
    {
        src = buf;
        dst = regs;
    }
    else
    {
        src = regs;
        dst = buf;
    }
    
    int i = 0;
    while (i < len)
    {
        uint32_t value = src[offset + i];
        int top = i + 4;
        int shift = 0;
        if (top > len)
        {
            top = len;
        }
        while (i < top)
        {
            dst[i++] =  (value >> shift) & 0xff;
            shift += 8;
        }
    }
    
    iounmap(regs);

    return len;
}

static int DbgAccessToMshr(struct vm_area_struct *vma, unsigned long addr, void *buf, int len, int write)
{
    uint8_t *src, *dst;
    int offset = (addr) - vma->vm_start;

    if (write)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToMshr - write attempt \n");
        return -EINVAL;
    }
    if (vma->vm_private_data == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToMshr - vma->vm_private_data NULL\n");
        return -EINVAL;
    }


    DtMemBlock_t *MemBlock = vma->vm_private_data;
    if (MemBlock == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToMshr - MemBlock NULL\n");
        return -EINVAL;
    }

    void __iomem *regs = ioremap(MemBlock->mStartPhyAddr, MemBlock->mMaxSize);
    if (regs == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DbgAccessToMshr - ioremap fail\n");
        return -EACCES;
    }

    if (write)
    {
        src = buf;
        dst = regs;
    }
    else
    {
        src = regs;
        dst = buf;
    }
    
    int i = 0;
    while (i < len)
    {
        uint32_t value = readl(&src[offset + i]);
        int top = i + 4;
        int shift = 0;
        if (top > len)
        {
            top = len;
        }
        while (i < top)
        {
            dst[i++] =  (value >> shift) & 0xff;
            shift += 8;
        }
    }
    
    iounmap(regs);

    return len;
}

static inline int custom_vma_access(struct vm_area_struct *vma, unsigned long addr, void *buf, int len, int write)
{
    if (vma->vm_private_data != NULL)
    {
        DtMemBlock_t *MemBlock = vma->vm_private_data;
        switch (MemBlock->MemoryType)
        {
            case MEM_TYPE_IO:
                return DbgAccessToRegs(vma, addr, buf, len, write);

            case MEM_TYPE_BUF:
                return DbgAccessToMshr(vma, addr, buf, len, write);
            
            default:
                return -EINVAL;
        }
    }

    return -EINVAL;
}


// //Below code needs to be implemented by your driver:
static struct vm_operations_struct custom_vm_ops = {
    .access = custom_vma_access,
};

void Chardev_ConfigureAlloc(DtMemBlock_t *apMemBlock, struct vm_area_struct* vma)
{
    vm_flags_t flags;
    switch (apMemBlock->MemoryType)
    {
    case MEM_TYPE_IO:
        flags = VM_IO;
        vma->vm_page_prot = pgprot_noncached(vma->vm_page_prot);
        vma->vm_ops = &custom_vm_ops;
        vma->vm_private_data = apMemBlock;
        break;
    
    default:
        flags = 0;
        vma->vm_page_prot = pgprot_cached(vma->vm_page_prot);
        vma->vm_ops = &custom_vm_ops;
        vma->vm_private_data = apMemBlock;
        break;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
        vm_flags_set(vma, flags);
#else
        vma->vm_flags |= flags;
#endif
}

int Chardev_MemMap(struct file* filp, struct vm_area_struct* vma)
{
    uint64_t lSize     = (unsigned long)(vma->vm_end - vma->vm_start);
    uint64_t lPhysAddr = (((uint64_t)vma->vm_pgoff) << PAGE_SHIFT);
    int lRet                = -EINVAL;
    uint16_t BlockIdx;
    bool TargetRegFound = false;
    IspDev_t *IspDev;

    // extract device control structure
    if (0 != Chardev_GetIspDev(filp, &IspDev))
    {
        pr_err(ISP_CLASS_NAME ": DevFileMmap, No devdata associated with file.\n");
        return -EFAULT;
    }
    // verify that device have mappable regions
    if (IspDev->mMemBlocks == NULL)
    {
        pr_err(ISP_CLASS_NAME ": DevFileMmap, No memory regions found.\n");
        return -EFAULT;
    }

    pr_devel(ISP_CLASS_NAME ": DevFileMmap\n\tf_path: %s\n\tstart: 0x%lx\n\tSize:%llx\n\tphyaddr: 0x%llx\n\tpgoff: 0x%lx\n\tdevname: %s\n", filp->f_path.dentry->d_name.name, vma->vm_start, lSize, lPhysAddr, vma->vm_pgoff, IspDev->mName );

    BlockIdx = 0;
    // find target region in device specification
    if (IspDev->mMemBlocks != NULL)
    {
        while (*IspDev->mMemBlocks[BlockIdx].mCompatible != 0 && *IspDev->mMemBlocks[BlockIdx].mFullName != 0)
        {
            if (IspDev->mMemBlocks[BlockIdx].mStartPhyAddr == lPhysAddr)
            {
                // verify that the requested size is not over the limit
                if (lSize <= IspDev->mMemBlocks[BlockIdx].mMaxSize)
                {
                    TargetRegFound = true;
                }
                else
                {
                    pr_err(ISP_CLASS_NAME ": DevFileMmap - wrong region size, expected %lld, got %lld\n", IspDev->mMemBlocks[BlockIdx].mMaxSize, lSize);
                }
                break;
            }
            BlockIdx++;
        }
    }
    else
    {
        pr_err(ISP_CLASS_NAME ": DevFileMmap - target device have no memory blocks.\n");
    }

    if (TargetRegFound)
    {
        Chardev_ConfigureAlloc(&IspDev->mMemBlocks[BlockIdx], vma);

        lRet = remap_pfn_range(vma, vma->vm_start, __phys_to_pfn(lPhysAddr), lSize, vma->vm_page_prot);
    }
    else
    {
        pr_err(ISP_CLASS_NAME ": DevFileMmap block not found.\n");
        lRet = -EINVAL;
    }

    if (0 == lRet)
    {
        pr_devel(ISP_CLASS_NAME ": DevFileMmap Success\n");
    }
    else
    {
        pr_err(ISP_CLASS_NAME ": DevFileMmap failed (%d)\n", lRet);
    }

    return lRet;
}