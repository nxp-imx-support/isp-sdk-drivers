/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_isi_dt_parse.c
 * @brief Allows proxy calls from user space to kernel space
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/of.h> /* Needed for device tree search */
#include <linux/of_irq.h> /* Needed for device tree search */
#include <linux/of_reserved_mem.h> /* Needed for device tree search */
#include <linux/of_address.h> /* Needed for device tree search */
#include <linux/clk.h>
#include <linux/errno.h>

#include "csi_isi_devs.h"

/*==============================================================================
*                         LOCAL FUNCTION PROTOTYPES
==============================================================================*/

int csi_isi_Dt_ClkEnaAll(csi_isi_Dev_t* apDev);

int csi_isi_Dt_ClkDisAll(csi_isi_Dev_t* apDev);

int csi_isi_Dt_UpdateDev(csi_isi_Dev_t* apDev);

/******************************************************************************/
/*                            LOCAL FUNCTIONS                                 */
/******************************************************************************/

/**
 * @brief Finds node with matching compatible and name string
 * 
 * @param apCompatible - compatible string to match
 * @param apName - name string to match
 * @param apOutNode - pointer to variable that should receive the node 
 * @return 0 on success. Negative error otherwise.
 */
static int Dt_FindNode( const char*             apCompatible,
                        const char*             apName,
                        struct device_node**    apOutNode)
{
    if (*apCompatible == 0)
    {
        pr_err(CSI_ISI_CLASS_NAME ": no compatible string.\n");
        return -EINVAL;
    }
    if (*apName == 0)
    {
        pr_err(CSI_ISI_CLASS_NAME ": no compatible string.\n");
        return -EINVAL;
    }

    struct device_node* lNode = NULL;
    do
    {
        /* of_find_compatible_node automatically calls  of_node_put() on oldnode */
        lNode = of_find_compatible_node(lNode,
                                        NULL,
                                        apCompatible);

        if (lNode == NULL)
        {
            /* reached the end of list, and lNode was not found */
            pr_info(CSI_ISI_CLASS_NAME ": no more compatible nodes found. Target not available %s.\n", apName);
            return -ENOENT;
        }

        if (0 != strcmp(lNode->full_name, apName))
        {
            pr_devel(CSI_ISI_CLASS_NAME ": skipping compatible node %s.\n", lNode->full_name);
            /* Full name doesn't much, must be different node with same compatible string. */
            continue;
        }

        *apOutNode = lNode;
        lNode = NULL;

        return 0;

    } while (lNode != NULL);

    // should never get here
    return -ENFILE;
}

/**
 * @brief Parses given node for framebuffer information
 * 
 * @param[IN/OUT] apMem - memory info structure to be updated
 * @param[IN] apNode - DTS node for associated device
 * @return 0 on success or -1 on failure. 
 */
static int Dt_MemParseBuf(          csi_isi_DtMemBlock_t*   apMem,
                            struct  device_node*            apNode)
{
    if (apMem->MemoryType != MEM_TYPE_BUF)
    {
        pr_err(CSI_ISI_CLASS_NAME ": Dt_MemParseBuf -> bad memory node type.\n");
        return -1;
    }

    struct device_node* MemNode = of_parse_phandle(apNode, "memory-region", 0);
    if (MemNode == NULL)
    {
        pr_err(CSI_ISI_CLASS_NAME ": memory node not found in %s.\n", apNode->full_name);
        return -1;
    }
    

    struct reserved_mem* MemInfo = of_reserved_mem_lookup(MemNode);
    if (MemInfo == NULL)
    {
        pr_err( CSI_ISI_CLASS_NAME ": reserved mem for frame buf not found in %s-%s.\n",
                apNode->full_name, MemNode->full_name);
        of_node_put(MemNode);
        return -1;
    }

    apMem->mStartPhyAddr = MemInfo->base;
    apMem->mMaxSize      = MemInfo->size;

    pr_info(CSI_ISI_CLASS_NAME ": reserved mem found %s-%s -> @0x%llx, size 0x%llx.\n",
            apNode->full_name,
            MemNode->full_name,
            MemInfo->base,
            MemInfo->size);

    of_node_put(MemNode);
    return 0;
}

/**
 * @brief Parses given node for register information
 * 
 * @param[IN/OUT] apMem - memory info structure to be updated
 * @param[IN] node - DTS node for associated device
 * @return 0 on success or -1 on failure. 
 */
static int Dt_MemParseRegs(         csi_isi_DtMemBlock_t*  apMem,
                            struct  device_node*        apNode)
{
    if (apMem->MemoryType != MEM_TYPE_IO)
    {
        pr_err(CSI_ISI_CLASS_NAME ": Dt_MemParseRegs -> bad memory node type.\n");
        return -1;
    }

    int lRet = of_property_read_reg(apNode,
                                    0,
                                    &apMem->mStartPhyAddr,
                                    &apMem->mMaxSize);
    if (lRet != 0)
    {
        pr_err(CSI_ISI_CLASS_NAME ": registers not found in node %s.\n", apNode->full_name);
        return -1;
    }


    pr_info(CSI_ISI_CLASS_NAME ": registers found %s -> @0x%llx, size 0x%llx.\n",
            apNode->full_name,
            apMem->mStartPhyAddr,
            apMem->mMaxSize);

    return 0;
}

/**
 * @brief Locates node associated with memory and calls appropriate parser
 * 
 * @param[IN/OUT] apMem - memory info structure to be updated
 * @return 0 on success or -1 on failure. 
 */
static int Dt_UpdateMem(csi_isi_DtMemBlock_t *apMem)
{
    struct device_node *lpNode;
    
    int lRet = Dt_FindNode( apMem->mCompatible,
                            apMem->mFullName,
                            &lpNode);

    if (lRet != 0)
    {
        return lRet;
    }

    if (lpNode == NULL)
    {
        return -ESRCH;
    }

    if (apMem->MemoryType == MEM_TYPE_BUF)
    {
        lRet = Dt_MemParseBuf(  apMem,
                                lpNode);
    }
    else if (apMem->MemoryType == MEM_TYPE_IO)
    {
        lRet = Dt_MemParseRegs( apMem,
                                lpNode);
    }
    else
    {
        pr_err(CSI_ISI_CLASS_NAME ": unknown mem type %d.\n", apMem->MemoryType);
        lRet = -1;
    }

    of_node_put(lpNode);
    lpNode = NULL;

    return lRet;
}

/**
 * @brief Locates node associated with IRQ and parses the node for IRQ information
 * 
 * @param[IN/OUT] apIrq - irq info structure to be updated
 * @return 0 on success or -1 on failure. 
 */
static int Dt_UpdateIrq(csi_isi_DtIrq_t *apIrq)
{
    struct device_node *alNode;
    
    int lRet = Dt_FindNode( apIrq->mCompatible,
                            apIrq->mFullName,
                            &alNode);

    if (lRet != 0)
    {
        return lRet;
    }

    if (alNode == NULL)
    {
        pr_err(CSI_ISI_CLASS_NAME ": failed to find node %s.\n", apIrq->mFullName);
        return -ESRCH;
    }

    int lRes = of_irq_get(  alNode,
                            apIrq->mIrqIdx);

    if (lRes > 0)
    {
        apIrq->mIrqId = lRes;

        pr_info(CSI_ISI_CLASS_NAME ": IRQ for %s found: %d.\n",
                alNode->full_name,
                apIrq->mIrqId);

        lRet = 0;
    }
    else
    {
        pr_err(CSI_ISI_CLASS_NAME ": failed to find irq %s.\n", apIrq->mFullName);
        lRet = -ENODEV;
    }


    of_node_put(alNode);
    alNode = NULL;

    return lRet;
}

/**
 * @brief Enables all clocks for geven DT node
 * 
 * @param apClk - specifies what DT node to enable
 * @return 0 on success. Negative error otherwise.
 */
static int Dt_ClkEnable(csi_isi_DtClk_t *apClk )
{
    struct device_node *alNode;
    
    int lRet = Dt_FindNode( apClk->mCompatible,
                            apClk->mFullName,
                            &alNode);

    if (lRet != 0)
    {
        return lRet;
    }

    if (alNode == NULL)
    {
        return -ESRCH;
    }

    struct  clk*    lNodeClock;
            int     lNodeIndex = -1;
            bool    lFoundSome = false;

    while (!IS_ERR(lNodeClock = of_clk_get(alNode, ++lNodeIndex)))
    {
        lFoundSome = true;

        pr_devel(CSI_ISI_CLASS_NAME ": enabling clock %s[%d].\n",
                alNode->full_name,
                lNodeIndex);

        lRet = clk_prepare_enable(lNodeClock);

        if (lRet != 0)
        {
            pr_err( CSI_ISI_CLASS_NAME ": err enabling clock %s[%d]: %d.\n",
                    alNode->full_name,
                    lNodeIndex,
                    lRet);
        }
        else
        {
            pr_devel(   CSI_ISI_CLASS_NAME ": clock %s[%d] enabled successfully.\n",
                        alNode->full_name,
                        lNodeIndex);
        }
    }

    if (!lFoundSome)
    {
        pr_err(CSI_ISI_CLASS_NAME ": node %s have no clocks.\n", alNode->full_name);
    }
    

    of_node_put(alNode);

    alNode = NULL;

    return lRet;
}

/**
 * @brief Disables all clocks for geven DT node
 * 
 * @param apClk - specifies what DT node to disable
 * @return 0 on success. Negative error otherwise.
 */
static int Dt_ClkDisable(csi_isi_DtClk_t *apClk)
{
    struct device_node *alNode;
    
    int lRet = Dt_FindNode( apClk->mCompatible,
                            apClk->mFullName,
                            &alNode);

    if (lRet != 0)
    {
        return lRet;
    }

    if (alNode == NULL)
    {
        return -ESRCH;
    }

    struct  clk*    lNodeClock;
            int     lNodeIndex = -1;
            bool    lFoundSome = false;

    while (!IS_ERR(lNodeClock = of_clk_get(alNode, ++lNodeIndex)))
    {
        lFoundSome = true;

        pr_devel(   CSI_ISI_CLASS_NAME ": disabling clock %s[%d].\n",
                    alNode->full_name,
                    lNodeIndex);

        clk_disable_unprepare(lNodeClock);

        pr_devel(   CSI_ISI_CLASS_NAME ": clock %s[%d] disabled.\n",
                    alNode->full_name,
                    lNodeIndex);
    }

    if (!lFoundSome)
    {
        pr_err(CSI_ISI_CLASS_NAME ": node %s have no clocks.\n", alNode->full_name);
    }

    of_node_put(alNode);

    alNode = NULL;

    return lRet;
}

/******************************************************************************/
/*                            PUBLIC FUNCTIONS                                */
/******************************************************************************/

/**
 * @brief Goes throu all of the DT nodes specived in mclks and enables all clocks in each one
 * 
 * @param apDev - local device holdong clk information
 * @return 0 on success. Negative error otherwise.
 */
int csi_isi_Dt_ClkEnaAll(csi_isi_Dev_t *apDev)
{
    if (apDev->mClks != NULL)
    {
        int lIdx = 0;

        while ( *apDev->mClks[lIdx].mCompatible != 0 &&
                *apDev->mClks[lIdx].mFullName   != 0)
        {
            if (0 != Dt_ClkEnable(&apDev->mClks[lIdx]))
            {
                pr_debug(   CSI_ISI_CLASS_NAME ": error activationg clocks and power for dev %s[%d].\n",
                            apDev->mName,
                            lIdx);
                return -1;
            }
            lIdx++;
        }
    }

    return 0;
}

/**
 * @brief Goes throu all of the DT nodes specived in mclks and disables all clocks in each one
 * 
 * @param apDev - local device holdong clk information
 * @return 0 on success. Negative error otherwise.
 */
int csi_isi_Dt_ClkDisAll(csi_isi_Dev_t *apDev)
{
    if (apDev->mClks != NULL)
    {
        int lIdx = 0;

        while ( *apDev->mClks[lIdx].mCompatible != 0 &&
                *apDev->mClks[lIdx].mFullName   != 0)
        {
            if (0 != Dt_ClkDisable(&apDev->mClks[lIdx]))
            {
                pr_debug(   CSI_ISI_CLASS_NAME ": error activationg clocks and power for dev %s[%d].\n",
                            apDev->mName,
                            lIdx);
                return -1;
            }
            lIdx++;
        }
    }

    return 0;
}

/**
 * @brief Updates device information by parsing device tree
 * 
 * @param apDev - device to update
 * @return 0 on success or -1 on err.
 */
int csi_isi_Dt_UpdateDev(csi_isi_Dev_t *apDev)
{
    pr_debug(CSI_ISI_CLASS_NAME ": parsing memory nodes for %s.\n", apDev->mName);
    if (apDev->mMemBlocks != NULL)
    {
        int lIdx = 0;
        while ( *apDev->mMemBlocks[lIdx].mCompatible    != 0 &&
                *apDev->mMemBlocks[lIdx].mFullName      != 0)
        {
            if (0 != Dt_UpdateMem(&apDev->mMemBlocks[lIdx]))
            {
                return -1;
            }
            lIdx++;
        }
    }

    pr_debug(CSI_ISI_CLASS_NAME ": parsing IRQ nodes for %s.\n", apDev->mName);

    if (apDev->mIrqs != NULL)
    {
        int lIdx = 0;
        while ( *apDev->mIrqs[lIdx].mCompatible != 0 &&
                *apDev->mIrqs[lIdx].mFullName != 0)
        {
            if (0 != Dt_UpdateIrq(&apDev->mIrqs[lIdx]))
            {
                return -1;
            }
            lIdx++;
        }
    }

    return 0;
}
