// SPDX-License-Identifier: MIT
#include <stdio.h>
#include "report.h"

int main(void)
{
    unsigned char report[64] = {4, 0, 0, 0x7d};
    for (size_t size = 0; size <= sizeof report; ++size) {
        if (size != 4 && brightness_key(report, size) != 0) {
            fprintf(stderr, "Accepted unexpected length %zu\n", size);
            return 1;
        }
    }
    for (int id = 0; id <= 255; ++id) {
        for (int code = 0; code <= 255; ++code) {
            report[0] = id;
            report[3] = code;
            int expected = 0;
            if (id == 4 && code == 125) expected = KEY_BRIGHTNESSDOWN;
            if (id == 4 && code == 126) expected = KEY_BRIGHTNESSUP;
            if (brightness_key(report, 4) != expected) {
                fprintf(stderr, "Unexpected key for id=%d code=%d\n", id, code);
                return 1;
            }
        }
    }
    // The two middle bytes are opaque. Only the ID and key byte select a key.
    report[0] = 4;
    report[3] = 0x7d;
    for (int value = 0; value <= 255; ++value) {
        report[1] = value;
        report[2] = 255 - value;
        if (brightness_key(report, 4) != KEY_BRIGHTNESSDOWN) return 1;
    }
    puts("Passed all report IDs, key codes and lengths.");
    return 0;
}
