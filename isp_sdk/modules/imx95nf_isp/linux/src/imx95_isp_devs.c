/*******************************************************************************
 * Copyright 2023-2025 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  imx95_isp_devs.c
 * @brief Defines location of IO values in device tree. Values from device tree
 * are loaded during initialization
 *******************************************************************************/

#include <linux/version.h> /* Needed for kernel version */
#include "imx95_isp_devs.h"
#include "imx95_isp_ioctl.h"

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/


#if !defined(A0) && !defined(B0)
    #error HW Revision not defined!
#endif


/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

/*==============================================================================
*                                  CONSTANTS
==============================================================================*/

/*==============================================================================
*                                  VARIABLES
==============================================================================*/

DtMemBlock_t IspMemRegions[ISP_MEM_CNT + 1] = {
    { .mCompatible = "nxp,imx95-b0-neoisp", .mFullName = "isp@4ae00000", .MemoryType = MEM_TYPE_IO}, // ISP
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .MemoryType = MEM_TYPE_IO}, // eDMA
    { .mCompatible = "nxp,imx-ispsdk-core", .mFullName = "cammixsdk@4ac10000", .MemoryType = MEM_TYPE_IO}, // CAMERAMIX Block Control
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtIrq_t IspIrqs[ISP_IRQ_CNT + 1] = {
    { .mCompatible = "nxp,imx95-b0-neoisp", .mFullName = "isp@4ae00000", .mIrqIdx = 0},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 0},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 1},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 2},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 3},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 4},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 5},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 6},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 7},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 8},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 9},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 10},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 11},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 12},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 13},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 14},
    { .mCompatible = "nxp,imx-ispsdk-edma", .mFullName = "edma@4ae10000", .mIrqIdx = 15},
    { .mCompatible = "", .mFullName = ""}, // Last block
};

DtClk_t IspClks[] = {
    { .mCompatible = "nxp,imx95-b0-neoisp", .mFullName = "isp@4ae00000"},
    { .mCompatible = "", .mFullName = ""}, // Last block
};

DtMemBlock_t CamMix_Mu0_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4ac60000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu1_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4ac70000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu2_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4ac80000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu3_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4ac90000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu4_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4aca0000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu5_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4acb0000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu6_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4acc0000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu7_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4acd0000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};
DtMemBlock_t CamMix_Mu8_regions[MU_MEM_CNT + 1] = {
    { .mCompatible = "fsl,imx95-mu-isp", .mFullName = "mailbox@4ace0000", .MemoryType = MEM_TYPE_BUF}, // framebuffer for this mu
    { .mCompatible = "", .mFullName = ""}, // Last block
};

/**
 * @brief List of all ISP devices
 **/
IspDev_t gIspDevs[ISPDEV_COUNT] = {
    { .mName = IOCTL_FILE_NAME, .mMemBlocks = NULL,                 .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_IOCTL },
    { .mName = "cammix00_isp",  .mMemBlocks = IspMemRegions,        .mIrqs = IspIrqs,           .mClks = IspClks,           .mType = ISPDEV_TYPE_ISP },
    { .mName = "cammix00_mu0",  .mMemBlocks = CamMix_Mu0_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu1",  .mMemBlocks = CamMix_Mu1_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu2",  .mMemBlocks = CamMix_Mu2_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu3",  .mMemBlocks = CamMix_Mu3_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu4",  .mMemBlocks = CamMix_Mu4_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu5",  .mMemBlocks = CamMix_Mu5_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu6",  .mMemBlocks = CamMix_Mu6_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu7",  .mMemBlocks = CamMix_Mu7_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
    { .mName = "cammix00_mu8",  .mMemBlocks = CamMix_Mu8_regions,   .mIrqs = NULL,              .mClks = NULL,              .mType = ISPDEV_TYPE_PIPE},
};

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/
