/*******************************************************************************
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_SIMPLE_FIFIO_H
#define IMX95_ISP_SIMPLE_FIFIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "linux/mutex.h"

/******************************************************************************/
/**
 * @file  imx95_isp_simple_fifo.h
 * @brief Simple fifo buffer with thread locking.
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

typedef struct
{
    /** @brief Read pointer */
    uint16_t mRp;
    /** @brief Write pointer */
    uint16_t mWp;
    /** @brief Max number of items that can be stored. */
    uint16_t mMaxSize;
    /** @brief size of a single item in uint8_t. */
    uint16_t mItemSize;
    /** @brief Current amount of items in buffer. */
    uint16_t mCount;
    /** @brief Buffer where to store the data */
    uint8_t *mData;
    /** @brief mutex protecting this structure members - kernel mutex is NOT recursive */
    struct mutex mLock;
}SFifo_t;


/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/*==============================================================================
*                                  FUNCTIONS
==============================================================================*/

/**
 * @brief Initializes fifo
 * 
 * @param apBuf - target fifo to init
 * @param apDataBuf - buffer where data will be stored (minumum size is aMaxItemCnt*aItemSize)
 * @param aMaxItemCnt - maximum items that fit into apDataBuf
 * @param aItemSize - size of a single item to store
 * @return 0 on success, -1 on err. 
 */
int SFifo_Init(SFifo_t *apBuf, void *apDataBuf, uint16_t aMaxItemCnt, uint16_t aItemSize);

void SFifo_Destroy(SFifo_t *apBuf);

int SFifo_Push(SFifo_t *apBuf, void *apItem);

int SFifo_Pop(SFifo_t *apBuf, void *apItem);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_SIMPLE_FIFIO_H */
