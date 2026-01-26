/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/


#ifndef IMX95_ISP_H
#define IMX95_ISP_H

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/
/**
 * @file  imx95_isp.h
 * @brief Public header for imx95_isp.ko
 * @details Note that only ioctl device file defined here, the rest of information is
 * obtained via ioctl calls
 *******************************************************************************/

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/
/**
 * @brief Sub-device types in this module
 */
typedef enum
{
    /** @brief camera mix core device */
    ISPDEV_TYPE_ISP,
    /** @brief Messaging unit device */
    ISPDEV_TYPE_PIPE,
    /** @brief Io-control device */
    ISPDEV_TYPE_IOCTL,
}IspDevType_t;

/**
 * @brief Device list (Device indexes)
 */
typedef enum
{
    ISPDEV_IOCTL,
    ISPDEV_ISP,
    ISPDEV_MU1,
    ISPDEV_MU2,
    ISPDEV_MU3,
    ISPDEV_MU4,
    ISPDEV_MU5,
    ISPDEV_MU6,
    ISPDEV_MU7,
    ISPDEV_MU8,
    ISPDEV_MU9,
    ISPDEV_COUNT
} IspDevIdx_t;

/**
 * @brief List of memory blocks in ISP device (indexes)
 */
typedef enum
{
    /** @brief ISP registers */
    ISP_MEM_REGS,
    /** @brief eDMA registers */
    ISP_MEM_EDMA,
    /** @brief Camera control registers (CSR) */
    ISP_MEM_CSR,

    ISP_MEM_CNT
} IspMemIdx_t;

/**
 * @brief Indexes of IRQs for core device.
 */
typedef enum
{
    /** @brief Stats ready */
    ISP_IRQ_STATS,
    /** @brief eDMA channel interrupts */
    ISP_IRQ_EDMA_CH0,
    ISP_IRQ_EDMA_CH1,
    ISP_IRQ_EDMA_CH2,
    ISP_IRQ_EDMA_CH3,
    ISP_IRQ_EDMA_CH4,
    ISP_IRQ_EDMA_CH5,
    ISP_IRQ_EDMA_CH6,
    ISP_IRQ_EDMA_CH7,
    ISP_IRQ_EDMA_CH8,
    ISP_IRQ_EDMA_CH9,
    ISP_IRQ_EDMA_CH10,
    ISP_IRQ_EDMA_CH11,
    ISP_IRQ_EDMA_CH12,
    ISP_IRQ_EDMA_CH13,
    ISP_IRQ_EDMA_CH14,
    ISP_IRQ_EDMA_CH15,

    ISP_IRQ_CNT,
} IspIrqIdx_t;

/**
 * @brief Memory blocks for Pipes
 */
typedef enum
{
    /** @brief Framebuffer allocated for this pipe by system architect via device tree */
    MU_MEM_FRAMEBUF,

    MU_MEM_CNT
} PipeMemIdx_t;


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

#endif /* #ifndef IMX95_ISP_H */
