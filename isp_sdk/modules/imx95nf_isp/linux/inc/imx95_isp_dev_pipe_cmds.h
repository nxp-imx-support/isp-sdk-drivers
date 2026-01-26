/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#ifndef IMX95_ISP_IOCTL_SPECIFIC_H
#define IMX95_ISP_IOCTL_SPECIFIC_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  imx95_isp_dev_pipe_cmds.h
 * @brief Public header for pipe device ioctl
 * NOTE: This header is intended for kernel space as well as for user space.
 * For kernel space all std types are defined by default
 * For user space <stdint.h> and <sys/ioctl.h> should be included before this header.
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

/*****************************************
 * Ioctl definitions
 ****************************************/

#define ISP_GET_LATEST_EVENT _IOWR('I', 0x20, GetIspEvent_t*)
#define ISP_ALLOC_REQ_EVENT _IOWR('I', 0x21, unsigned long)
#define ISP_SCHEDULE_TASK _IOWR('I', 0x30, ScheduleTask_t*)
#define ISP_CHANGE_MODE _IOWR('I', 0x31, ChangeMode_t*)
#define ISP_GET_META _IOWR('I', 0x32, GetMetaData_t*)

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

#pragma pack(push, 1)

/** needs to match with ispdrv_ErrParam_RamError_Ids_t */
typedef enum
{
    ISP_EVT_ERROR,
    ISP_EVT_FRAME_DONE,
} IspEventId_t;

typedef enum
{
    ISP_ERR_ISM,
    ISP_ERR_KO_MODULE,
} IspErrId_t;

typedef struct
{
    IspErrId_t mErrId;
    uint32_t mParam;
} IspEvent_Err_t;

typedef struct
{
    uint32_t mErr;
    uint64_t mTaskAddr;
} IspEvent_FrameDone_t;

typedef union
{
    IspEvent_Err_t mError;
    IspEvent_FrameDone_t mFrameDone;
} IspEvent_t;

typedef struct
{
    /** @brief [OUT] Event ID */
    IspEventId_t mId;
    /** @brief [OUT] Event Data - specific to event ID */
    IspEvent_t mData;
} GetIspEvent_t;

typedef struct
{
    /** @brief [IN] Task HW address */
    uint64_t mTaskAddr;
} ScheduleTask_t;

typedef struct
{
    /** @brief [IN] New mode to set */
    uint8_t mNewMode;
} ChangeMode_t;

typedef struct
{
    /** @brief [IN] profiling index */
    uint8_t mIndex;
    /** @brief [OUT] ISP metadata */
    uint32_t mData[16];
} GetMetaData_t;

#pragma pack(pop)

/******** End of Ioctl definitions *************/

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

/*==============================================================================
*                                  FUNCTIONS
==============================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IMX95_ISP_IOCTL_SPECIFIC_H */
