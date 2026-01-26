/*******************************************************************************
 * Copyright 2023-2024 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 ******************************************************************************/
 /* TODO: make the file common between drivers */

.global csi_isi_flush_and_invalidate_dcache_range
csi_isi_flush_and_invalidate_dcache_range:
  mrs x3, CTR_EL0
  ubfx  x3, x3, #16, #4
  mov x2, #4
  lsl x2, x2, x3
  add x1, x0, x1
  sub x3, x2, #1
  bic x0, x0, x3
csi_isi_dflushinvalidate_loop:
  dc  civac, x0
  add x0, x0, x2
  cmp x0, x1
  b.lo    csi_isi_dflushinvalidate_loop
  dsb sy
  ret

.global csi_isi_invalidate_dcache_range
csi_isi_invalidate_dcache_range:
  mrs x3, CTR_EL0
  ubfx  x3, x3, #16, #4
  mov x2, #4
  lsl x2, x2, x3
  add x1, x0, x1
  sub x3, x2, #1
  bic x0, x0, x3
csi_isi_inv_dflush_loop:
  dc  ivac, x0
  add x0, x0, x2
  cmp x0, x1
  b.lo    csi_isi_inv_dflush_loop
  dsb ish
  ret

.global csi_isi_flush_dcache_range
csi_isi_flush_dcache_range:
  mrs x3, CTR_EL0
  ubfx  x3, x3, #16, #4
  mov x2, #4
  lsl x2, x2, x3
  add x1, x0, x1
  sub x3, x2, #1
  bic x0, x0, x3
csi_isi_dflush_loop:
  dc  cvac, x0
  add x0, x0, x2
  cmp x0, x1
  b.lo    csi_isi_dflush_loop
  dsb sy
  ret
