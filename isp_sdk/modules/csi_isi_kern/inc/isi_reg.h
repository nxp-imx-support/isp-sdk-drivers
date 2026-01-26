/*******************************************************************************
 * Copyright 2024, 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/
#if !defined(ISI_REG_H_)
#define ISI_REG_H_

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup ISI_Peripheral_Access_Layer ISI Peripheral Access Layer
 * @{
 */

/*==============================================================================
*                             DEFINES AND MACROS
==============================================================================*/

#define __IO volatile
#define __I volatile
#define __O volatile

/* bit definitions */
#define CHNL_STS_BUF1_ACTIVE ((uint32_t)(1U << 8U))
#define CHNL_STS_BUF2_ACTIVE ((uint32_t)(1U << 9U))
#define CHNL_STS_FRM_STRD ((uint32_t)(1U << 29U))
#define CHNL_STS_LINE_STRD ((uint32_t)(1U << 30U))
#define CHNL_IER_FRM_RCVD_EN ((uint32_t)(1U << 29U))
#define CHNL_EN ((uint32_t)(1U << 31U)) /** CHNL_CTRL: Channel processing enabled */

/*==============================================================================
*                                  TYPEDEFS
==============================================================================*/

#pragma pack(push, 1)

/**
 * @brief ISI - Register Layout Typedef
 *
 */
typedef struct {
  __IO  uint32_t    CHNL_CTRL;                /**< Channel Control Register,                                          offset: 0x00 */
  __IO  uint32_t    CHNL_IMG_CTRL;            /**< Channel Image Control Register,                                    offset: 0x04 */
  __IO  uint32_t    CHNL_OUT_BUF_CTRL;        /**< Channel Output Buffer Control Register,                            offset: 0x08 */
  __IO  uint32_t    CHNL_IMG_CFG;             /**< Channel Image Configuration,                                       offset: 0x0C */
  __IO  uint32_t    CHNL_IER;                 /**< Channel Interrupt Enable Register,                                 offset: 0x10 */
  __I   uint32_t    CHNL_STS;                 /**< Channel Status Register,                                           offset: 0x14 */
  __IO  uint32_t    CHNL_SCALE_FACTOR;        /**< Channel Scale Factor Register,                                     offset: 0x18 */
  __IO  uint32_t    CHNL_SCALE_OFFSET;        /**< Channel Scale Offset Register,                                     offset: 0x1C */
  __IO  uint32_t    CHNL_CROP_ULC;            /**< Channel Crop Upper Left Corner Coordinate Register,                offset: 0x20 */
  __IO  uint32_t    CHNL_CROP_LRC;            /**< Channel Crop Lower Right Corner Coordinate Register,               offset: 0x24 */
  __IO  uint32_t    CHNL_CSC_COEFF0;          /**< Channel Color Space Conversion Coefficient Register 0,             offset: 0x28 */
  __IO  uint32_t    CHNL_CSC_COEFF1;          /**< Channel Color Space Conversion Coefficient Register 1,             offset: 0x2C */
  __IO  uint32_t    CHNL_CSC_COEFF2;          /**< Channel Color Space Conversion Coefficient Register 2,             offset: 0x30 */
  __IO  uint32_t    CHNL_CSC_COEFF3;          /**< Channel Color Space Conversion Coefficient Register 3,             offset: 0x34 */
  __IO  uint32_t    CHNL_CSC_COEFF4;          /**< Channel Color Space Conversion Coefficient Register 4,             offset: 0x38 */
  __IO  uint32_t    CHNL_CSC_COEFF5;          /**< Channel Color Space Conversion Coefficient Register 5,             offset: 0x3C */
  __IO  uint32_t    CHNL_ROI_0_ALPHA;         /**< Channel Alpha Value Register for Region of Interest 0,             offset: 0x40 */
  __IO  uint32_t    CHNL_ROI_0_ULC;           /**< Channel Upper Left Coordinate Register for Region of Interest 0,   offset: 0x44 */
  __IO  uint32_t    CHNL_ROI_0_RLC;           /**< Channel Lower Right Coordinate Register for Region of Interest 0,  offset: 0x48 */
  __IO  uint32_t    CHNL_ROI_1_ALPHA;         /**< Channel Alpha Value Register for Region of Interest 1,             offset: 0x4C */
  __IO  uint32_t    CHNL_ROI_1_ULC;           /**< Channel Upper Left Coordinate Register for Region of Interest 1,   offset: 0x50 */
  __IO  uint32_t    CHNL_ROI_1_RLC;           /**< Channel Lower Right Coordinate Register for Region of Interest 1,  offset: 0x54 */
  __IO  uint32_t    CHNL_ROI_2_ALPHA;         /**< Channel Alpha Value Register for Region of Interest 2,             offset: 0x58 */
  __IO  uint32_t    CHNL_ROI_2_ULC;           /**< Channel Upper Left Coordinate Register for Region of Interest 2,   offset: 0x5C */
  __IO  uint32_t    CHNL_ROI_2_RLC;           /**< Channel Lower Right Coordinate Register for Region of Interest 2,  offset: 0x60 */
  __IO  uint32_t    CHNL_ROI_3_ALPHA;         /**< Channel Alpha Value Register for Region of Interest 3,             offset: 0x64 */
  __IO  uint32_t    CHNL_ROI_3_ULC;           /**< Channel Upper Left Coordinate Register for Region of Interest 3,   offset: 0x68 */
  __IO  uint32_t    CHNL_ROI_3_RLC;           /**< Channel Lower Right Coordinate Register for Region of Interest 3,  offset: 0x6C */
  __IO  uint32_t    CHNL_OUT_BUF1_ADDR_Y;     /**< Channel RGB or Luma (Y) Output Buffer 1 Address,                   offset: 0x70 */
  __IO  uint32_t    CHNL_OUT_BUF1_ADDR_U;     /**< Channel Chroma (U/Cb/UV/CbCr) Output Buffer 1 Address,             offset: 0x74 */
  __IO  uint32_t    CHNL_OUT_BUF1_ADDR_V;     /**< Channel Chroma (V/Cr) Output Buffer 1 Address,                     offset: 0x78 */
  __IO  uint32_t    CHNL_OUT_BUF_PITCH;       /**< Channel Output Buffer Pitch,                                       offset: 0x7C */

  __IO  uint32_t    CHNL_IN_BUF_ADDR;         /**< Channel Input Buffer Address,                                      offset: 0x80 */
  __IO  uint32_t    CHNL_IN_BUF_PITCH;        /**< Channel Input Buffer Pitch,                                        offset: 0x84 */
  __IO  uint32_t    CHNL_MEM_RD_CTRL;         /**< Channel Memory Read Control,                                       offset: 0x88 */

  __IO  uint32_t    CHNL_OUT_BUF2_ADDR_Y;     /**< Channel RGB or Luma (Y) Output Buffer 2 Address,                   offset: 0x8C */
  __IO  uint32_t    CHNL_OUT_BUF2_ADDR_U;     /**< Channel Chroma (U/Cb/UV/CbCr) Output Buffer 2 Address,             offset: 0x90 */
  __IO  uint32_t    CHNL_OUT_BUF2_ADDR_V;     /**< Channel Chroma (V/Cr) Output Buffer 2 Address,                     offset: 0x94 */
  __IO  uint32_t    CHNL_SCL_IMG_CFG;         /**< Channel Scaled Image Configuration,                                offset: 0x98 */
  __IO  uint32_t    CHNL_FLOW_CTRL;           /**< Channel Flow Control Register,                                     offset: 0x9C */
  __IO  uint32_t    CHNL_Y_BUF1_XTND_ADDR;    /**< Channel Output Y-Buffer 1 Extended Address Bits Register,          offset: 0xA0 */
  __IO  uint32_t    CHNL_U_BUF1_XTND_ADDR;    /**< Channel Output U-Buffer 1 Extended Address Bits Register,          offset: 0xA4 */
  __IO  uint32_t    CHNL_V_BUF1_XTND_ADDR;    /**< Channel Output V-Buffer 1 Extended Address Bits Register,          offset: 0xA8 */
  __IO  uint32_t    CHNL_Y_BUF2_XTND_ADDR;    /**< Channel Output Y-Buffer 2 Extended Address Bits Register,          offset: 0xAC */
  __IO  uint32_t    CHNL_U_BUF2_XTND_ADDR;    /**< Channel Output U-Buffer 2 Extended Address Bits Register,          offset: 0xB0 */
  __IO  uint32_t    CHNL_V_BUF2_XTND_ADDR;    /**< Channel Output V-Buffer 2 Extended Address Bits Register,          offset: 0xB4 */
  __IO  uint32_t    CHNL_IN_BUF_XTND_ADDR;    /**< Channel Input Buffer Extended Address Bits Register,               offset: 0xB8 */
  __IO  uint32_t    RESERVED;

  __IO  uint32_t    PIXEL_DATA_ADDR_OFFSET;   /**< RAW32 Pixel Data Offset,                                           offset: 0xC0 */
  __IO  uint32_t    STAT_DATA_ADDR_OFFSET;    /**< RAW32 Statistics Data Offset,                                      offset: 0xC4 */
  __IO  uint32_t    CHNL_IMG_CFG2;            /**< Channel Image Configuration 2,                                     offset: 0xC8 */
  __IO  uint32_t    CHNL_IMG_CFG3;            /**< Channel Image Configuration 3,                                     offset: 0xCC */
  __IO  uint32_t    CHNL_OUT_BUF_MAX_SIZE_Y;  /**< Channel RGB or Luma (Y) Output Buffer Max Size,                    offset: 0xD0 */
  __IO  uint32_t    CHNL_OUT_BUF_MAX_SIZE_U;  /**< Channel Chroma (U/Cb/UV/CbCr) Output Buffer Max Size,              offset: 0xD4 */
  __IO  uint32_t    CHNL_OUT_BUF_MAX_SIZE_V;  /**< Channel Chroma (V/Cr) Output Buffer Max Size,                      offset: 0xD8 */
} isi_Regs_t;

/*!
 * @}
 */ /* end of group ISI_Peripheral_Access_Layer */

#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif  /* #if !defined(ISI_REG_H_) */
