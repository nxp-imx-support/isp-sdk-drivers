/*******************************************************************************
 * Copyright 2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/

#if !defined(CSI_REG_H_)
#define CSI_REG_H_

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup CSI_Peripheral_Access_Layer CSI Peripheral Access Layer
 * @{
 */

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

#define __IO    volatile
#define __I     volatile
#define __O     volatile

#define CGD_VC_COUNT 8u

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

#pragma pack(push, 1)

/**
 * @brief MIPI CSI0 - Register Layout Typedef, 0x4ad30000
 */
typedef struct {
  __O   uint32_t VERSION;                       // offset: 0h; Core version
  __IO  uint32_t N_LANES;                       // offset: 4h; Number of lanes
  __IO  uint32_t CSI2_RESETN;                   // offset: 8h; Logic Reset
  __O   uint32_t INT_ST_MAIN;                   // offset: Ch; Main interrupt status
  __IO  uint32_t DATA_IDS_1;                    // offset: 10h; Data Type fields for Data ID Monitors 1
  __IO  uint32_t DATA_IDS_2;                    // offset: 14h; Data Type fields for Data ID Monitors 2
  __IO  uint32_t RESERVED_0[6];
  __IO  uint32_t DATA_IDS_VC_1;                 // offset: 30h; Virtual Channel fields for Data ID Monitors 1
  __IO  uint32_t DATA_IDS_VC_2;                 // offset: 34h; Virtual Channel fields for Data ID Monitors 2
  __IO  uint32_t RESERVED_1[2];
  __IO  uint32_t PHY_SHUTDOWNZ;                 // offset: 40h; PHY Shutdown
  __IO  uint32_t DPHY_RSTZ;                     // offset: 44h; DPHY reset
  __O   uint32_t PHY_RX;                        // offset: 48h; RX PHY status
  __O   uint32_t PHY_STOPSTATE;                 // offset: 4Ch; STOPSTATE PHY status
  __IO  uint32_t PHY_TEST_CTRL0;                // offset: 50h; D-PHY Test and Control interface 0
  __IO  uint32_t PHY_TEST_CTRL1;                // offset: 54h; D-PHY Test and Control interface 1
  __IO  uint32_t RESERVED_2[2];

  __IO  uint32_t PPI_PG_PATTERN_VRES;                   // offset: 60h; Pattern Generator vertical Resolution
  __IO  uint32_t PPI_PG_PATTERN_HRES;                   // offset: 64h; Pattern Generator horizontal Resolution
  __IO  uint32_t PPI_PG_CONFIG;                         // offset: 68h; Pattern Generator
  __IO  uint32_t PPI_PG_ENABLE;                         // offset: 6ch; Pattern Generator Enable
  __IO  uint32_t PPI_PG_STATUS;                         // offset: 70h; Pattern Generator Status
  __IO uint32_t RESERVED_3[3];
  __IO  uint32_t IMX93_IPI_MODE;                              // offset: 80h; IPI Mode
  __IO  uint32_t IMX93_IPI_VCID;                              // offset: 84h; IPI Virtual Channel
  __IO  uint32_t IMX93_IPI_DATA_TYPE;                         // offset: 88h; IPI Data Type
  __IO  uint32_t IMX93_IPI_MEM_FLUSH;                         // offset: 8Ch; IPI Flush Memory
  __IO  uint32_t IMX93_IPI_HSA_TIME;                          // offset: 90h; IPI HSA
  __IO  uint32_t IMX93_IPI_HBP_TIME;                          // offset: 94h; IPI HBP
  __IO  uint32_t IMX93_IPI_HSD_TIME;                          // offset: 98h; IPI HSD
  __IO  uint32_t IMX93_IPI_HLINE_TIME;                        // offset: 9Ch; IPI HLINE
  __IO  uint32_t IMX93_IPI_SOFTRSTN;                          // offset: A0h; IPI Soft Reset
  __IO uint32_t RESERVED_4[2];
  __IO  uint32_t IMX93_IPI_ADV_FEATURES;                      // offset: ACh; IPI Advanced Features
  __IO  uint32_t IMX93_IPI_VSA_LINES;                         // offset: B0h; IPI VSA
  __IO  uint32_t IMX93_IPI_VBP_LINES;                         // offset: B4h; IPI VBP
  __IO  uint32_t IMX93_IPI_VFP_LINES;                         // offset: B8h; IPI VFP
  __IO  uint32_t IMX93_IPI_VACTIVE_LINES;                     // offset: BCh; IPI VACTIVE

  __IO  uint32_t RESERVED_5[2];
  __O   uint32_t VC_EXTENSION;                  // offset: C8h; Virtual Channel Extension
  __O   uint32_t PHY_CAL;                       // offset: CCh; PHY Calibration
  __IO  uint32_t RESERVED_6[4];
  __IO  uint32_t INT_ST_PHY_FATAL;              // offset: E0h; Fatal interruption caused by PHY
  __IO  uint32_t INT_MSK_PHY_FATAL;             // offset: E4h; Mask for fatal interruption caused by PHY
  __IO  uint32_t INT_FORCE_PHY_FATAL;           // offset: E8h; Force for fatal interruption caused by PHY
  __IO  uint32_t RESERVED_7;
  __O   uint32_t INT_ST_PKT_FATAL;              // offset: F0h; Fatal interruption caused during Packet Construction
  __IO  uint32_t INT_MSK_PKT_FATAL;             // offset: F4h; Mask for fatal interruption caused during Packet Construction
  __IO  uint32_t INT_FORCE_PKT_FATAL;           // offset: F8h; Force for fatal interruption caused during Packet Construction
  __IO  uint32_t RESERVED_8[5];
  __O   uint32_t INT_ST_PHY;                    // offset: 110h; Interruption caused by PHY
  __IO  uint32_t INT_MSK_PHY;                   // offset: 114h; Mask for interruption caused by PHY
  __IO  uint32_t INT_FORCE_PHY;                 // offset: 118h; Force for interruption caused by PHY
  __IO  uint32_t RESERVED_9[5];
  __O   uint32_t INT_ST_LINE;                   // offset: 130h; Interruption occurred during Line construction
  __IO  uint32_t INT_MSK_LINE;                  // offset: 134h; Mask for interruption occurred during Line construction
  __IO  uint32_t INT_FORCE_LINE;                // offset: 138h; Force for interruption occurred during Line construction
  __IO  uint32_t RESERVED_10;

  __IO  uint32_t IMX93_INT_ST_IPI_FATAL;                      // offset: 140h; Fatal Interruption Caused by IPI Interface
  __IO  uint32_t IMX93_INT_MSK_IPI_FATAL;                     // offset: 144h; Mask for Fatal Interruption Caused by IPI Interface
  __IO  uint32_t IMX93_INT_FORCE_IPI_FATAL;                   // offset: 148h; Force for Fatal Interruption Caused by IPI Interface

  __IO  uint32_t RESERVED_11[77];
  __O   uint32_t INT_ST_BNDRY_FRAME_FATAL;      // offset: 280h; Fatal Interruption caused by Frame Boundaries
  __IO  uint32_t INT_MSK_BNDRY_FRAME_FATAL;     // offset: 284h; Mask for fatal interruption caused by Frame Boundaries
  __IO  uint32_t INT_FORCE_BNDRY_FRAME_FATAL;   // offset: 288h; Force for fatal interruption caused by Frame Boundaries
  __IO  uint32_t RESERVED_12;
  __O   uint32_t INT_ST_SEQ_FRAME_FATAL;        // offset: 290h; Fatal Interruption caused by Frame Sequence
  __IO  uint32_t INT_MSK_SEQ_FRAME_FATAL;       // offset: 294h; Mask for fatal interruption caused by Frame Sequence
  __IO  uint32_t INT_FORCE_SEQ_FRAME_FATAL;     // offset: 298h; Force for fatal interruption caused by Frame Sequence
  __IO  uint32_t RESERVED_13;
  __O   uint32_t INT_ST_CRC_FRAME_FATAL;        // offset: 2A0h; Fatal Interruption caused by Frame CRC
  __IO  uint32_t INT_MSK_CRC_FRAME_FATAL;       // offset: 2A4h; Mask for fatal interruption caused by Frame CRC
  __IO  uint32_t INT_FORCE_CRC_FRAME_FATAL;     // offset: 2A8h; Force for fatal interruption caused by Frame CRC
  __IO  uint32_t RESERVED_14;
  __O   uint32_t INT_ST_PLD_CRC_FATAL;          // offset: 2B0h; Fatal Interruption caused by Payload CRC
  __IO  uint32_t INT_MSK_PLD_CRC_FATAL;         // offset: 2B4h; Mask for fatal interruption caused by Payload CRC
  __IO  uint32_t INT_FORCE_PLD_CRC_FATAL;       // offset: 2B8h; Force for fatal interruption caused by Payload CRC
  __IO  uint32_t RESERVED_15;
  __O   uint32_t INT_ST_DATA_ID;                // offset: 2C0h; Interruption caused by Data Type
  __IO  uint32_t INT_MSK_DATA_ID;               // offset: 2C4h; Mask for interruption caused by Data Type
  __IO  uint32_t INT_FORCE_DATA_ID;             // offset: 2C8h; Force for interruption caused by Data Type
  __IO  uint32_t RESERVED_16;
  __O   uint32_t INT_ST_ECC_CORRECTED;          // offset: 2D0h; Interruption caused by Header single bit errors
  __IO  uint32_t INT_MSK_ECC_CORRECTED;         // offset: 2D4h; Mask for interruption caused by Header single bit errors
  __IO  uint32_t INT_FORCE_ECC_CORRECTED;       // offset: 2D8h; Force for interruption caused by Header single bit errors
  __IO  uint32_t RESERVED_17[9];
  __IO  uint32_t SCRAMBLING;                    // offset: 300h; Data De-Scrambling
  __IO  uint32_t SCRAMBLING_SEED1;              // offset: 304h; De-scrambler seed for lane1
  __IO  uint32_t SCRAMBLING_SEED2;              // offset: 308h; De-scrambler seed for lane2
  __IO  uint32_t SCRAMBLING_SEED3;              // offset: 30Ch; De-scrambler seed for lane3
  __IO  uint32_t SCRAMBLING_SEED4;              // offset: 310h; De-scrambler seed for lane4
} mipi_csi0_Regs_t;

/**
 * @brief PHY CSR - Register Layout Typedef, 0x4ad2000
 */
typedef struct {
  __IO  uint32_t STANDALONE_PHY_MODE_CONTROL;         // offset: 0h;
  __IO  uint32_t STANDALONE_PHY_FREQ_CONTROL;         // offset: 4h;
  __IO  uint32_t STANDALONE_PHY_TEST_MODE_CONTROL;    // offset: 8h;
  __O   uint32_t STANDALONE_PHY_TEST_MODE_STATUS;     // offset: Ch;
  __IO  uint32_t STANDALONE_PHY_TEST_IO_CONT;         // offset: 10h;
  __IO  uint32_t RESERVED[59];
  /* MIPI TX PHY CSR - Register Layout Typedef */
  __IO  uint32_t COMBO_PHY_MODE_CONTROL;              // offset: 100h;
  __IO  uint32_t COMBO_PHY_FREQ_CONTROL;              // offset: 104h;
  __IO  uint32_t COMBO_PHY_TEST_MODE_CONTROL;         // offset: 108h;
  __O   uint32_t COMBO_PHY_TEST_MODE_STATUS;          // offset: 10Ch;
  __IO  uint32_t COMBO_PHY_TEST_IO_CONT;              // offset: 110h;
} phy_csr_Regs_t;

/**
 * @brief CAMERA CSR - Register Layout Typedef, 0x4ac10000
 */
typedef struct {
  __IO  uint32_t ISP_Clock_gating_control;                // offset: 0h; ISP Clock gating control
  __IO  uint32_t ISP_AxCache_control;                     // offset: 4h; ISP AxCache control
  __IO  uint32_t ISP_QoS_setting;                         // offset: 8h; ISP QoS setting
  __IO  uint32_t ISI_AxCache_control;                     // offset: Ch; ISI AxCache control
  __IO  uint32_t ISI_QoS_setting;                         // offset: 10h; ISI QoS setting
  __IO  uint32_t Panic_Qos;                               // offset: 14h; ISI Panic QoS setting
  __I   uint32_t Init_pending_Tx;                         // offset: 18h; Init_pending_Tx
  uint32_t RESERVED_0;
  __IO uint32_t CSI0_VCx_interlaced_Line_count_set[CGD_VC_COUNT]; // offset: 20h; Virtual Channel interlaced Line count
  __IO uint32_t CSI0_VC_interlaced_ctrl; // offset: 40h; CSI0 VC Interlaced Control
  __IO uint32_t CSI0_VC_Interlaced_error; // offset: 44h; CSI0 VC Interlaced Error
  __IO uint32_t CSI0_YUV420_first_line_even; // offset: 48h; CSI0 YUV420 First Line Even
  uint32_t RESERVED_1;
  __IO  uint32_t CSI0_RAW32_CTR;                          // offset: 50h; CSI0 RAW32 Control
  __IO  uint32_t CSI0_STREAM_FENCING_CTRL;                // offset: 54h; Stream fencing control.
  __I   uint32_t CSI0_STREAM_FENCING_STATUS;              // offset: 58h; Stream fencing status.
  uint32_t RESERVED_2;
  __IO uint32_t CSI0_NP_data_type_VC[CGD_VC_COUNT]; // offset: 60h; CSI0 VC0 non-pixel data type
  __IO uint32_t CSI0_Pixel_data_ctrl_VC[CGD_VC_COUNT]; // offset: 80h; CSI0 Pixel Data Control VC0

  __IO uint32_t CSI0_Route_Pixel_data_type_VC[CGD_VC_COUNT]; // offset: A0h; CSI0 Route Pixel Data Type VC0
  __IO uint32_t CSI0_Non_Pixel_data_ctrl_VC[CGD_VC_COUNT]; // offset: C0h; CSI0 Non-Pixel Data Control VC0
  __IO uint32_t CSI0_Pixel_data_type_VC[CGD_VC_COUNT]; // offset: E0h; CSI0 Pixel Data Type VC0
  __IO uint32_t CSI0_Pixel_data_type_err_VC[CGD_VC_COUNT]; // offset: 100h; CSI0 Pixel Data Type Error VC0
  __IO uint32_t CSI1_VCx_interlaced_Line_count_set[CGD_VC_COUNT]; // offset: 120h; Virtual Channel interlaced Line count
  __IO uint32_t CSI1_VC_interlaced_ctrl; // offset: 140h; CSI1 VC Interlaced Control
  __IO uint32_t CSI1_VC_Interlaced_error; // offset: 144h; CSI1 VC Interlaced Error
  __IO uint32_t CSI1_YUV420_first_line_even; // offset: 148h; CSI1 YUV420 First Line Even
  uint32_t RESERVED_3;
  __IO  uint32_t CSI1_RAW32_CTR;                          // offset: 150h; CSI1 RAW32 Control
  __IO  uint32_t CSI1_STREAM_FENCING_CTRL;                // offset: 154h; Stream fencing control.
  __I   uint32_t CSI1_STREAM_FENCING_STATUS;              // offset: 158h; Stream fencing status.
  uint32_t RESERVED_4;
  __IO uint32_t CSI1_NP_data_type_VC[CGD_VC_COUNT]; // offset: 160h; CSI1 VC0 non-pixel data type
  __IO uint32_t CSI1_Pixel_data_ctrl_VC[CGD_VC_COUNT]; // offset: 180h; Control of the routing of the pixel data on Pixel link virtual channel.
  __IO uint32_t CSI1_Route_Pixel_data_type_VC[CGD_VC_COUNT]; // offset: 1A0h; CSI1 Route Pixel Data Type VC0
  __IO uint32_t CSI1_Non_Pixel_data_ctrl_VC[CGD_VC_COUNT]; // offset: 1C0h; CSI1 Non-Pixel Data Control VC0
  __IO uint32_t CSI1_Pixel_data_type_VC[CGD_VC_COUNT]; // offset: 1E0h; CSI1 Pixel Data Type VC0
  __IO uint32_t CSI1_Pixel_data_type_err_VC[CGD_VC_COUNT]; // offset: 200h; CSI1 Pixel Data Type Error VC0
  __IO uint32_t CSI0_Pixel_link_RAW10_format; // offset: 220h; Pixel link RAW10 format
  __IO uint32_t CSI1_Pixel_link_RAW10_format; // offset: 224h; Pixel link RAW10 format
  __IO uint32_t CSI0_Buffer_Overflow; // offset: 228h; Buffer Overflow
  __IO uint32_t CSI1_Buffer_Overflow; // offset: 22Ch; Buffer Overflow
  uint32_t RESERVED_5[52];
  __IO  uint32_t CM0P_ADDR_OFFSET1;                       // offset: 300h; Cortex-M0+ Address Offset 1
  __IO  uint32_t CM0P_ADDR_OFFSET2;                       // offset: 304h; Cortex-M0+ Address Offset 2
  __IO  uint32_t CM0P_CPUWAIT;                            // offset: 308h; Cortex-M0+ CPUWAIT
  __IO  uint32_t CM0P_CTL;                                // offset: 30Ch; Cortex-M0+ Control
  __I   uint32_t CM0P_STAT;                               // offset: 310h; Cortex-M0+ Status
  __IO  uint32_t LPCAC_Error;                             // offset: 314h; LPCAC Error
  __IO  uint32_t LPCAC_Error_Addr;                        // offset: 318h; LPCAC Error Address
  __IO  uint32_t LPCAC_Error_Data;                        // offset: 31Ch; LPCAC Error Data
  __IO  uint32_t ISP_config;                              // offset: 320h; ISP Configuration
} camera_csr_Regs_t;

/**
 * @brief CAMERA.DSI_CSI_COMBO_COMPLEX_CSI1.DSI base address: 4ACF0000h
 */
typedef struct
{
    __IO uint32_t MIPI_DSI_VERSION; // offset: 0h;
    __IO uint32_t MIPI_DSI_PWR_UP; // offset: 4h;
    __IO uint32_t MIPI_DSI_CLKMGR_CFG; // offset: 8h;
    __IO uint32_t MIPI_DSI_DPI_VCID; // offset: Ch;
    __IO uint32_t MIPI_DSI_DPI_COLOR_CODING; // offset: 10h;
    __IO uint32_t MIPI_DSI_DPI_CFG_POL; // offset: 14h;
    __IO uint32_t MIPI_DSI_DPI_LP_CMD_TIM; // offset: 18h;
    __IO uint32_t MIPI_DSI_PCKHDL_CFG; // offset: 2Ch;
    __IO uint32_t MIPI_DSI_GEN_VCID; // offset: 30h;
    __IO uint32_t MIPI_DSI_MODE_CFG; // offset: 34h;
    __IO uint32_t MIPI_DSI_VID_MODE_CFG; // offset: 38h;
    __IO uint32_t MIPI_DSI_VID_PKT_SIZE; // offset: 3Ch;
    __IO uint32_t MIPI_DSI_VID_NUM_CHUNKS; // offset: 40h;
    __IO uint32_t MIPI_DSI_VID_NULL_SIZE; // offset: 44h;
    __IO uint32_t MIPI_DSI_VID_HSA_TIME; // offset: 48h;
    __IO uint32_t MIPI_DSI_VID_HBP_TIME; // offset: 4Ch;
    __IO uint32_t MIPI_DSI_VID_HLINE_TIME; // offset: 50h;
    __IO uint32_t MIPI_DSI_VID_VSA_LINES; // offset: 54h;
    __IO uint32_t MIPI_DSI_VID_VBP_LINES; // offset: 58h;
    __IO uint32_t MIPI_DSI_VID_VFP_LINES; // offset: 5Ch;
    __IO uint32_t MIPI_DSI_VID_VACTIVE_LINES; // offset: 60h;
    __IO uint32_t MIPI_DSI_EDPI_CMD_SIZE; // offset: 64h;
    __IO uint32_t MIPI_DSI_CMD_MODE_CFG; // offset: 68h;
    __IO uint32_t MIPI_DSI_GEN_HDR; // offset: 6Ch;
    __IO uint32_t MIPI_DSI_GEN_PLD_DATA; // offset: 70h;
    __IO uint32_t MIPI_DSI_CMD_PKT_STATUS; // offset: 74h;
    __IO uint32_t MIPI_DSI_TO_CNT_CFG; // offset: 78h;
    __IO uint32_t MIPI_DSI_HS_RD_TO_CNT; // offset: 7Ch;
    __IO uint32_t MIPI_DSI_LP_RD_TO_CNT; // offset: 80h;
    __IO uint32_t MIPI_DSI_HS_WR_TO_CNT; // offset: 84h;
    __IO uint32_t MIPI_DSI_LP_WR_TO_CNT; // offset: 88h;
    __IO uint32_t MIPI_DSI_BTA_TO_CNT; // offset: 8Ch;
    __IO uint32_t MIPI_DSI_SDF_3D; // offset: 90h;
    __IO uint32_t MIPI_DSI_LPCLK_CTRL; // offset: 94h;
    __IO uint32_t MIPI_DSI_PHY_TMR_LPCLK_CFG; // offset: 98h;
    __IO uint32_t MIPI_DSI_PHY_TMR_CFG; // offset: 9Ch;
    __IO uint32_t MIPI_DSI_PHY_RSTZ; // offset: A0h;
    __IO uint32_t MIPI_DSI_PHY_IF_CFG; // offset: A4h;
    __IO uint32_t MIPI_DSI_PHY_ULPS_CTRL; // offset: A8h;
    __IO uint32_t MIPI_DSI_PHY_TX_TRIGGERS; // offset: ACh;
    __IO uint32_t MIPI_DSI_PHY_STATUS; // offset: B0h;
    __IO uint32_t MIPI_DSI_PHY_TST_CTRL0; // offset: B4h;
    __IO uint32_t MIPI_DSI_PHY_TST_CTRL1; // offset: B8h;
    __IO uint32_t MIPI_DSI_INT_ST0; // offset: BCh;
    __IO uint32_t MIPI_DSI_INT_ST1; // offset: C0h;
    __IO uint32_t MIPI_DSI_INT_MSK0; // offset: C4h;
    __IO uint32_t MIPI_DSI_INT_MSK1; // offset: C8h;
    __IO uint32_t MIPI_DSI_PHY_CAL; // offset: CCh;
    uint32_t RESERVED_0; // offset: D0h;
    uint32_t RESERVED_1; // offset: D4h;
    __IO uint32_t MIPI_DSI_INT_FORCE0; // offset: D8h;
    __IO uint32_t MIPI_DSI_INT_FORCE1; // offset: DCh;
    __IO uint32_t MIPI_DSI_AUTO_ULPS_MODE; // offset: E0h;
    __IO uint32_t MIPI_DSI_AUTO_ULPS_ENTRY_DELAY; // offset: E4h;
    __IO uint32_t MIPI_DSI_AUTO_ULPS_WAKEUP_TIME; // offset: E8h;
    uint32_t RESERVED_2; // offset: ECh;
    __IO uint32_t MIPI_DSI_DSC_PARAMETER; // offset: F0h;
    __IO uint32_t MIPI_DSI_PHY_TMR_RD_CFG; // offset: F4h;
    __IO uint32_t MIPI_DSI_AUTO_ULPS_MIN_TIME; // offset: F8h;
    uint32_t RESERVED_3; // offset: fch;
    __IO uint32_t MIPI_DSI_VID_SHADOW_CTRL; // offset: 100h;
    uint32_t RESERVED_4; // offset: 104h;
    uint32_t RESERVED_5; // offset: 108h;
    __IO uint32_t MIPI_DSI_DPI_VCID_ACT; // offset: 10Ch;
    __IO uint32_t MIPI_DSI_DPI_COLOR_CODING_ACT; // offset: 110h;
    uint32_t RESERVED_6; // offset: 114h;
    __IO uint32_t MIPI_DSI_DPI_LP_CMD_TIM_ACT; // offset: 118h;
    __IO uint32_t MIPI_DSI_EDPI_TE_HW_CFG; // offset: 11Ch;
    uint32_t RESERVED_7[6];
    __IO uint32_t MIPI_DSI_VID_MODE_CFG_ACT; // offset: 138h;
    __IO uint32_t MIPI_DSI_VID_PKT_SIZE_ACT; // offset: 13Ch;
    __IO uint32_t MIPI_DSI_VID_NUM_CHUNKS_ACT; // offset: 140h;
    __IO uint32_t MIPI_DSI_VID_NULL_SIZE_ACT; // offset: 144h;
    __IO uint32_t MIPI_DSI_VID_HSA_TIME_ACT; // offset: 148h;
    __IO uint32_t MIPI_DSI_VID_HBP_TIME_ACT; // offset: 14Ch;
    __IO uint32_t MIPI_DSI_VID_HLINE_TIME_ACT; // offset: 150h;
    __IO uint32_t MIPI_DSI_VID_VSA_LINES_ACT; // offset: 154h;
    __IO uint32_t MIPI_DSI_VID_VBP_LINES_ACT; // offset: 158h;
    __IO uint32_t MIPI_DSI_VID_VFP_LINES_ACT; // offset: 15Ch;
    __IO uint32_t MIPI_DSI_VID_VACTIVE_LINES_ACT; // offset: 160h;
    uint32_t RESERVED_8; // offset: 164h;
    __IO uint32_t MIPI_DSI_VID_PKT_STATUS; // offset: 168h;
    uint32_t RESERVED_9[9];
    __IO uint32_t MIPI_DSI_SDF_3D_ACT; // offset: 190h;
} csi_combo_dsi_Regs_t;

/**
 * @brief CAMERA.DSI_MASTER_CSR base address: 4AD1_0000h
 */
typedef struct
{
    __IO uint32_t DSI_Clock_gating_control; // offset: 0h;
    __IO uint32_t DSI_PIXEL_LINK_CONTROL; // offset: 4h;
    __IO uint32_t DSI_Clock_setting; // offset: 8h;
} dsi_csr_Regs_t;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif  /* #if !defined(CSI_REG_H_) */
