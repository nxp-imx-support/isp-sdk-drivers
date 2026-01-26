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
#include <linux/of.h> /* Needed for device tree search */
#include <linux/of_irq.h> /* Needed for device tree search */
#include <linux/of_reserved_mem.h> /* Needed for device tree search */
#include <linux/of_address.h> /* Needed for device tree search */
#include <linux/clk.h>
#include <linux/errno.h>

#include "imx95_isp_devs.h"
#include "imx95_isp_dt_parse.h"

/**
 * @brief Finds node with matching compatible and name string
 * 
 * @param apCompatible - compatible string to match
 * @param apName - name string to match
 * @param apOutNode - pointer to variable that should receive the node 
 * @return 0 on success. Negative error otherwise.
 */
static int Dt_FindNode(const char *apCompatible, const char *apName, struct device_node **apOutNode)
{
    if (*apCompatible == 0)
    {
        pr_err(ISP_CLASS_NAME ": No compatible string.\n");
        return -EINVAL;
    }
    if (*apName == 0)
    {
        pr_err(ISP_CLASS_NAME ": No compatible string.\n");
        return -EINVAL;
    }

    struct device_node* node = NULL;
    do
    {
        /* of_find_compatible_node automatically calls  of_node_put() on oldnode */
        node = of_find_compatible_node(node, NULL, apCompatible);

        if (node == NULL)
        {
            /* reached the end of list, and node was not found */
            pr_info(ISP_CLASS_NAME ": no more compatible nodes found. Target not available %s \n", apName);
            return -ENOENT;
        }

        if (0 != strcmp(node->full_name, apName))
        {
            pr_devel(ISP_CLASS_NAME ": Skipping compatible node %s \n", node->full_name);
            /* Full name doesn't much, must be different node with same compatible string. */
            continue;
        }

        *apOutNode = node;
        node = NULL;

        return 0;

    } while (node != NULL);

    // should never get here
    return -ENFILE;
}

/**
 * @brief Parses given node for framebuffer information
 * 
 * @param[IN/OUT] apMem - memory info structure to be updated
 * @param[IN] node - DTS node for associated device
 * @return 0 on success or -1 on failure. 
 */
static int Dt_MemParseBuf(DtMemBlock_t *apMem, struct device_node* node)
{
    if (apMem->MemoryType != MEM_TYPE_BUF)
    {
        pr_err(ISP_CLASS_NAME ": Dt_MemParseBuf -> bad memory node type.\n");
        return -1;
    }

    struct device_node* MemNode = of_parse_phandle(node, "memory-region", 0);
    if (MemNode == NULL)
    {
        pr_err(ISP_CLASS_NAME ": memory node not found in %s.\n", node->full_name);
        return -1;
    }
    

    struct reserved_mem* MemInfo = of_reserved_mem_lookup(MemNode);
    if (MemInfo == NULL)
    {
        pr_err(ISP_CLASS_NAME ": Reserved mem for frame buf not found in %s-%s.\n", node->full_name, MemNode->full_name);
        of_node_put(MemNode);
        return -1;
    }

    apMem->mStartPhyAddr = MemInfo->base;
    apMem->mMaxSize      = MemInfo->size;
    pr_info(ISP_CLASS_NAME ": Reserved mem found %s-%s -> @0x%llx, size 0x%llx\n", node->full_name, MemNode->full_name, MemInfo->base, MemInfo->size);
    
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
static int Dt_MemParseRegs(DtMemBlock_t *apMem, struct device_node* node)
{
    if (apMem->MemoryType != MEM_TYPE_IO)
    {
        pr_err(ISP_CLASS_NAME ": Dt_MemParseRegs -> bad memory node type.\n");
        return -1;
    }

    int ret = of_property_read_reg(node, 0, &apMem->mStartPhyAddr, &apMem->mMaxSize);
    if (ret != 0)
    {
        pr_err(ISP_CLASS_NAME ": registers not found in node %s.\n", node->full_name);
        return -1;
    }


    pr_info(ISP_CLASS_NAME ": Registers found %s -> @0x%llx, size 0x%llx\n", node->full_name, apMem->mStartPhyAddr, apMem->mMaxSize);
    return 0;
}

/**
 * @brief Locates node associated with memory and calls appropriate parser
 * 
 * @param[IN/OUT] apMem - memory info structure to be updated
 * @return 0 on success or -1 on failure. 
 */
static int Dt_UpdateMem(DtMemBlock_t *apMem)
{
    struct device_node *node;
    
    int ret = Dt_FindNode(apMem->mCompatible, apMem->mFullName, &node);

    if (ret != 0)
    {
        pr_err(ISP_CLASS_NAME ": Dt_FindNode() err %d \n", ret);
        return ret;
    }

    if (node == NULL)
    {
        pr_err(ISP_CLASS_NAME ": Node not found compatible: %s, name:%s\n", apMem->mCompatible, apMem->mFullName);
        return -ESRCH;
    }

    if (apMem->MemoryType == MEM_TYPE_BUF)
    {
        ret = Dt_MemParseBuf(apMem, node);
    }
    else if (apMem->MemoryType == MEM_TYPE_IO)
    {
        ret = Dt_MemParseRegs(apMem, node);
    }
    else
    {
        pr_err(ISP_CLASS_NAME ": Unknown mem type %d \n", apMem->MemoryType);
        ret = -1;
    }

    of_node_put(node);
    node = NULL;

    return ret;
}

/**
 * @brief Locates node associated with IRQ and parses the node for IRQ information
 * 
 * @param[IN/OUT] apIrq - irq info structure to be updated
 * @return 0 on success or -1 on failure. 
 */
static int Dt_UpdateIrq(DtIrq_t *apIrq)
{
    struct device_node *node;
    
    int ret = Dt_FindNode(apIrq->mCompatible, apIrq->mFullName, &node);

    if (ret != 0)
    {
        return ret;
    }

    if (node == NULL)
    {
        return -ESRCH;
    }

    int res = of_irq_get(node, apIrq->mIrqIdx);
    if (res > 0)
    {
        apIrq->mIrqId = res;
        pr_info(ISP_CLASS_NAME ": Irq for %s found: %d\n", node->full_name, apIrq->mIrqId);
        ret = 0;
    }
    else
    {
        ret = -ENODEV;
    }


    of_node_put(node);
    node = NULL;

    return ret;
}

/**
 * @brief Enables all clocks for geven DT node
 * 
 * @param apClk - specifies what DT node to enable
 * @return 0 on success. Negative error otherwise.
 */
static int dt_ClkEnable(DtClk_t *apClk )
{
    struct device_node *node;
    
    int ret = Dt_FindNode(apClk->mCompatible, apClk->mFullName, &node);

    if (ret != 0)
    {
        return ret;
    }

    if (node == NULL)
    {
        return -ESRCH;
    }

    struct clk* Nodeclock;
    int nodeindex = -1;
    bool FoundSome = false;
    while (!IS_ERR(Nodeclock = of_clk_get(node, ++nodeindex)))
    {
        FoundSome = true;

        pr_devel(ISP_CLASS_NAME ": enabling clock %s[%d] \n", node->full_name, nodeindex);
        ret = clk_prepare_enable(Nodeclock);
        if (ret != 0)
        {
            pr_err(ISP_CLASS_NAME ": err enabling clock %s[%d]: %d\n", node->full_name, nodeindex, ret);
        }
        else
        {
            pr_devel(ISP_CLASS_NAME ": clock %s[%d] enabled successfully\n", node->full_name, nodeindex);
        }
    }
    if (!FoundSome)
    {
        pr_err(ISP_CLASS_NAME ": node %s have no clocks\n", node->full_name);
    }
    

    of_node_put(node);
    node = NULL;

    return ret;
}

/**
 * @brief Goes throu all of the DT nodes specived in mclks and enables all clocks in each one
 * 
 * @param apDev - local device holdong clk information
 * @return 0 on success. Negative error otherwise.
 */
int dt_ClkEnableAll(IspDev_t *apDev)
{
    if (apDev->mClks != NULL)
    {
        int i = 0;
        while (*apDev->mClks[i].mCompatible != 0 && *apDev->mClks[i].mFullName != 0)
        {
            if (0 != dt_ClkEnable(&apDev->mClks[i]))
            {
                pr_debug(ISP_CLASS_NAME ": Error activationg clocks and power for dev %s[%d] \n", apDev->mName, i);
                return -1;
            }
            i++;
        }
    }

    return 0;
}

/**
 * @brief Disables all clocks for geven DT node
 * 
 * @param apClk - specifies what DT node to disable
 * @return 0 on success. Negative error otherwise.
 */
static int dt_ClkDisable(DtClk_t *apClk)
{
    
    struct device_node *node;
    
    int ret = Dt_FindNode(apClk->mCompatible, apClk->mFullName, &node);
    if (ret != 0)
    {
        return ret;
    }

    if (node == NULL)
    {
        return -ESRCH;
    }

    struct clk* Nodeclock;
    int nodeindex = -1;
    bool FoundSome = false;
    while (!IS_ERR(Nodeclock = of_clk_get(node, ++nodeindex)))
    {
        FoundSome = true;

        pr_devel(ISP_CLASS_NAME ": disabling clock %s[%d] \n", node->full_name, nodeindex);
        clk_disable_unprepare(Nodeclock);
        pr_devel(ISP_CLASS_NAME ": clock %s[%d] disabled.\n", node->full_name, nodeindex);
    }
    if (!FoundSome)
    {
        pr_err(ISP_CLASS_NAME ": node %s have no clocks\n", node->full_name);
    }

    of_node_put(node);
    node = NULL;

    return ret;
}


/**
 * @brief Goes throu all of the DT nodes specived in mclks and disables all clocks in each one
 * 
 * @param apDev - local device holdong clk information
 * @return 0 on success. Negative error otherwise.
 */
int dt_ClkDisableAll(IspDev_t *apDev)
{
    if (apDev->mClks != NULL)
    {
        int i = 0;
        while (*apDev->mClks[i].mCompatible != 0 && *apDev->mClks[i].mFullName != 0)
        {
            if (0 != dt_ClkDisable(&apDev->mClks[i]))
            {
                pr_debug(ISP_CLASS_NAME ": Error activationg clocks and power for dev %s[%d] \n", apDev->mName, i);
                return -1;
            }
            i++;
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
int Dt_UpdateDev(IspDev_t *apDev)
{
    pr_debug(ISP_CLASS_NAME ": Parsing Memory nodes for %s \n", apDev->mName);
    if (apDev->mMemBlocks != NULL)
    {
        int i = 0;
        while (*apDev->mMemBlocks[i].mCompatible != 0 && *apDev->mMemBlocks[i].mFullName != 0)
        {
            if (0 != Dt_UpdateMem(&apDev->mMemBlocks[i]))
            {
                return -1;
            }
            i++;
        }
    }

    pr_debug(ISP_CLASS_NAME ": Parsing irq nodes for %s \n", apDev->mName);
    if (apDev->mIrqs != NULL)
    {
        int i = 0;
        while (*apDev->mIrqs[i].mCompatible != 0 && *apDev->mIrqs[i].mFullName != 0)
        {
            if (0 != Dt_UpdateIrq(&apDev->mIrqs[i]))
            {
                return -1;
            }
            i++;
        }
    }

    return 0;
}
