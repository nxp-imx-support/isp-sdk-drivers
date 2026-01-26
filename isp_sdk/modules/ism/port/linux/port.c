/*
 * Copyright 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "linux/ktime.h"


uint32_t prvGetTimeUs(void)
{
    uint32_t t = ktime_get_ns() / 1000;

    return t;
}
