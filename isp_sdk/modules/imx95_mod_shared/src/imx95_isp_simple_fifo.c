/*******************************************************************************
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_simple_fifo.c
 * @brief Simple fifo buffer with thread locking.
 *******************************************************************************/

#include <linux/module.h> /* Needed by all modules */
#include <linux/kernel.h> /* Needed for KERN_INFO */
#include <linux/version.h> /* Information about kernel version */
#include <linux/printk.h>

#include "imx95_isp_simple_fifo.h"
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

static int Push(SFifo_t *apBuf, void *apItem)
{
    if (apBuf->mCount >= (apBuf->mMaxSize))
    {
        return -EAGAIN;
    }

    memcpy(apBuf->mData + (apBuf->mWp * apBuf->mItemSize), apItem, apBuf->mItemSize);
    apBuf->mWp = (apBuf->mWp + 1) % apBuf->mMaxSize;
    apBuf->mCount++;

    return 0;
}

static int Pop(SFifo_t *apBuf, void *apItem)
{
    if (apBuf->mCount <= 0)
    {
        return -EAGAIN;
    }

    memcpy(apItem, apBuf->mData + (apBuf->mRp * apBuf->mItemSize), apBuf->mItemSize);
    apBuf->mRp = (apBuf->mRp + 1) % apBuf->mMaxSize;
    apBuf->mCount--;

    return 0;
}

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/


int SFifo_Init(SFifo_t *apBuf, void *apDataBuf, uint16_t aMaxItemCnt, uint16_t aItemSize)
{
    if (apBuf == NULL || apDataBuf == NULL)
    {
        return -EINVAL;
    }

    memset(apBuf, 0, sizeof(SFifo_t));
    apBuf->mData = apDataBuf;
    apBuf->mMaxSize = aMaxItemCnt;
    apBuf->mItemSize = aItemSize;
    apBuf->mWp = 0;
    apBuf->mRp = 0;
    mutex_init(&apBuf->mLock);

    return 0;
}

void SFifo_Destroy(SFifo_t *apBuf)
{
    if (apBuf == NULL)
    {
        return;
    }

    mutex_destroy(&apBuf->mLock);
    memset(apBuf, 0, sizeof(SFifo_t));
}

int SFifo_Push(SFifo_t *apBuf, void *apItem)
{
    if (apBuf == NULL)
    {
        return -EINVAL;
    }

    if (0 != mutex_lock_interruptible(&apBuf->mLock))
    {
        return -ETXTBSY;
    }

    int ret = Push(apBuf, apItem);

    mutex_unlock(&apBuf->mLock);

    return ret;
}


int SFifo_Pop(SFifo_t *apBuf, void *apItem)
{
    if (apBuf == NULL)
    {
        return -EINVAL;
    }

    if (0 != mutex_lock_interruptible(&apBuf->mLock))
    {
        return -ETXTBSY;
    }

    int ret = Pop(apBuf, apItem);

    mutex_unlock(&apBuf->mLock);

    return ret;
}