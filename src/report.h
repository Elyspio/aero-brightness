// SPDX-License-Identifier: MIT
#pragma once
#include <linux/input-event-codes.h>
#include <stddef.h>

// Vendor report 4 on USB 1044:7a3b. Only the last byte selects a key.
static inline int brightness_key(const unsigned char *report, size_t size)
{
    if (size != 4 || report[0] != 4)
        return 0;

    switch (report[3]) {
    case 0x7d: return KEY_BRIGHTNESSDOWN;
    case 0x7e: return KEY_BRIGHTNESSUP;
    default:   return 0;
    }
}
