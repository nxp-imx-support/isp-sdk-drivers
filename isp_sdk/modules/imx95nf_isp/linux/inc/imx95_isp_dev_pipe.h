/*******************************************************************************
 * Copyright 2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_DEV_PIPE_H
#define IMX95_ISP_DEV_PIPE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "imx95_isp_devs.h"
#include "imx95_isp_simple_fifo.h"
#include "imx95_isp_dev_pipe_cmds.h"

/******************************************************************************/
/**
 * @file  imx95_isp_dev_pipe.h
 * @brief Device file for accessing pipe information stored in DTB (device tree)
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

#define MAX_ISPDRV_EVENT_CNT    (10U)
#define NUMBER_OF_ISM_STAT_LINES (64)

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/


typedef struct
{
    /** @brief Read pointer */
    uint16_t mRp;
    /** @brief Write pointer */
    uint16_t mWp;
    /** @brief Amount of active messages in buffer */
    uint16_t mMsgCnt;
    /** @brief Messages */
    void* mData[];
}Cbuf_t;

typedef struct
{
    /** @brief synchronisation queue for signalling poll events on /dev/file_name */
    struct wait_queue_head mEventQueue;
    /** @brief Counter of how many times this device is opened */
    uint8_t mOpenCounter;
    /** @brief Indication which (if any) client have the pipe currently allocated */
    struct file *mHolder;

    /** @brief Buffer for storing device event messages */
    SFifo_t mEventsForIspDrv;

    GetIspEvent_t mIspDrvEventBuf[MAX_ISPDRV_EVENT_CNT];
} DevDataPipe_t;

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
 * @brief Register new pipe device for THIS_MODULE
 *
 * @return 0 on success or -Err on failure.
 *
 * @details If err is returned, cleanup is performed so no residue persist.
 *      Mutex protects against race conditions (infinite wait).
 */
int PipeDev_Register(IspDev_t *apDev);

/**
 * @brief Unregisters and removes pipe device
 *
 * @details Mutex protects against race conditions (infinite wait).
 */
void PipeDev_Unregister(IspDev_t *apDev);

int PipeDev_AddIspDrvEvent(IspDev_t *apIspDev, GetIspEvent_t *apItem);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_DEV_PIPE_H */
