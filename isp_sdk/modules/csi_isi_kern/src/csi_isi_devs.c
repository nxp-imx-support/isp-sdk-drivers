/*******************************************************************************
 * Copyright 2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

/******************************************************************************/
/**
 * @file  csi_isi_devs.c
 * @brief Defines location of IO values in device tree. Values from device tree 
 * are loaded during initialization
 *******************************************************************************/

#include "csi_isi_devs.h"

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

// CSI
csi_isi_DtMemBlock_t gCsiItecRegions[] = {
    {.mCompatible = "nxp,imx-ispsdk-core", .mFullName = "cammixsdk@4ac10000", .MemoryType = MEM_TYPE_IO}, //  CSI_CAM_CSR_IDX,  CAMERA_CSR, imx95-19x19-evk-jtag-itec.dtso
    {.mCompatible = "syscon", .mFullName = "syscon@4ad20000", .MemoryType = MEM_TYPE_IO}, // CSI_PHY_CSR_IDX, COMBO_PHY_CSR + MIPI_TX_PHY_CSR, imx95-19x19-evk-csi-isi-itec.dtso
    {.mCompatible = "snps,dw-mipi-csi2", .mFullName = "csi@4ad30000", .MemoryType = MEM_TYPE_IO}, // CSI_MIPI_CSI0_IDX, CSI0, imx95.dtsi
    {.mCompatible = "snps,dw-mipi-csi2", .mFullName = "csi@4ad40000", .MemoryType = MEM_TYPE_IO}, // CSI_MIPI_CSI1_IDX, CSI1, imx95.dtsi
    {.mCompatible = "nxp,imx95-mipi-dsi", .mFullName = "dsi@4acf0000", .MemoryType = MEM_TYPE_IO}, // DSI_CSI1_IDX, DSI for CSI1  imx95.dtsi
    {.mCompatible = "nxp,imx95-display-master-csr", .mFullName = "syscon@4ad10000", .MemoryType = MEM_TYPE_IO}, // DSI_CSR_IDX, Display Master CSR memory map
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtClk_t gCsiItecClks[] = {
    { .mCompatible = "fsl,imx95-dphy-rx",         .mFullName = "dphy-rx"}, // DPHY RX
    {.mCompatible = "fsl,imx95-combo-rx",        .mFullName = "combo-rx"}, // COMBO RX
    {            .mCompatible = "syscon", .mFullName = "syscon@4ad20000"}, // COMBO_PHY_CSR + MIPI_TX_PHY_CSR
    { .mCompatible = "snps,dw-mipi-csi2",    .mFullName = "csi@4ad30000"}, // CSI0
    { .mCompatible = "snps,dw-mipi-csi2",    .mFullName = "csi@4ad40000"}, // CSI1
    {.mCompatible = "nxp,imx95-mipi-dsi",    .mFullName = "dsi@4acf0000"}, // DSI_CSI1_IDX, DSI for CSI1  imx95.dtsi
    {                  .mCompatible = "",                .mFullName = ""}, // Last block
};

csi_isi_DtIrq_t gCsiItecIrqs[] = {
    {.mCompatible = "snps,dw-mipi-csi2", .mFullName = "csi@4ad30000", .mIrqIdx = 0}, // CSI0 374, imx95.dtsi
    {.mCompatible = "snps,dw-mipi-csi2", .mFullName = "csi@4ad40000", .mIrqIdx = 0}, // CSI1 375, imx95.dtsi
    {.mCompatible = "", .mFullName = ""}, // Last block
};

// ISI
csi_isi_DtMemBlock_t gIsiItecRegionsChn0[] = {
    {.mCompatible = "itec-isi-0", .mFullName = "itecisi0@4ad50000", .MemoryType = MEM_TYPE_IO}, // control registers for ISI
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn0[] = {
    {.mCompatible = "itec-isi-0", .mFullName = "itecisi0@4ad50000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn1[] = {
    {.mCompatible = "itec-isi-1", .mFullName = "itecisi1@4ad60000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn1[] = {
    {.mCompatible = "itec-isi-1", .mFullName = "itecisi1@4ad60000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn2[] = {
    {.mCompatible = "itec-isi-2", .mFullName = "itecisi2@4ad70000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn2[] = {
    {.mCompatible = "itec-isi-2", .mFullName = "itecisi2@4ad70000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn3[] = {
    {.mCompatible = "itec-isi-3", .mFullName = "itecisi3@4ad80000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn3[] = {
    {.mCompatible = "itec-isi-3", .mFullName = "itecisi3@4ad80000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn4[] = {
    {.mCompatible = "itec-isi-4", .mFullName = "itecisi4@4ad90000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn4[] = {
    {.mCompatible = "itec-isi-4", .mFullName = "itecisi4@4ad90000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn5[] = {
    {.mCompatible = "itec-isi-5", .mFullName = "itecisi5@4ada0000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn5[] = {
    {.mCompatible = "itec-isi-5", .mFullName = "itecisi5@4ada0000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn6[] = {
    {.mCompatible = "itec-isi-6", .mFullName = "itecisi6@4adb0000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn6[] = {
    {.mCompatible = "itec-isi-6", .mFullName = "itecisi6@4adb0000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

csi_isi_DtMemBlock_t gIsiItecRegionsChn7[] = {
    {.mCompatible = "itec-isi-7", .mFullName = "itecisi7@4adc0000", .MemoryType = MEM_TYPE_IO},
    {.mCompatible = "", .mFullName = ""}, // Last block
};
csi_isi_DtIrq_t gIsiItecIrqsChn7[] = {
    {.mCompatible = "itec-isi-7", .mFullName = "itecisi7@4adc0000", .mIrqIdx = 0},
    {.mCompatible = "", .mFullName = ""}, // Last block
};

/**
 * @brief List of all CISI devices
 **/
csi_isi_Dev_t gCsiIsiDevs[DEV_COUNT] = {
    {.mName = CSI_ISI_IOCTL_FILE_NAME,                .mMemBlocks = NULL,             .mIrqs = NULL,         .mClks = NULL, .mType = DEV_TYPE_IOCTL},
    {             .mName = "itec_csi",     .mMemBlocks = gCsiItecRegions,     .mIrqs = gCsiItecIrqs, .mClks = gCsiItecClks,   .mType = DEV_TYPE_CSI},
    {        .mName = "itec_isi_chn0", .mMemBlocks = gIsiItecRegionsChn0, .mIrqs = gIsiItecIrqsChn0,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    {        .mName = "itec_isi_chn1", .mMemBlocks = gIsiItecRegionsChn1, .mIrqs = gIsiItecIrqsChn1,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    {        .mName = "itec_isi_chn2", .mMemBlocks = gIsiItecRegionsChn2, .mIrqs = gIsiItecIrqsChn2,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    {        .mName = "itec_isi_chn3", .mMemBlocks = gIsiItecRegionsChn3, .mIrqs = gIsiItecIrqsChn3,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    // {        .mName = "itec_isi_chn4", .mMemBlocks = gIsiItecRegionsChn4, .mIrqs = gIsiItecIrqsChn4,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    // {        .mName = "itec_isi_chn5", .mMemBlocks = gIsiItecRegionsChn5, .mIrqs = gIsiItecIrqsChn5,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    // {        .mName = "itec_isi_chn6", .mMemBlocks = gIsiItecRegionsChn6, .mIrqs = gIsiItecIrqsChn6,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
    // {        .mName = "itec_isi_chn7", .mMemBlocks = gIsiItecRegionsChn7, .mIrqs = gIsiItecIrqsChn7,         .mClks = NULL,   .mType = DEV_TYPE_ISI},
};

/*==============================================================================
*                               LOCAL FUNCTIONS
==============================================================================*/

/*==============================================================================
*                              GLOBAL FUNCTIONS
==============================================================================*/
