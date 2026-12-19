// SPDX-License-Identifier: MIT
#include <errno.h>
#include <linux/hidraw.h>
#include <linux/input.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "device.h"
#include "report.h"

bool is_aero_keyboard(int hid)
{
    struct hidraw_devinfo info = {0};
    char phys[256] = {0};
    if (ioctl(hid, HIDIOCGRAWINFO, &info) < 0 || info.bustype != BUS_USB ||
        (uint16_t)info.vendor != 0x1044 || (uint16_t)info.product != 0x7a3b ||
        ioctl(hid, HIDIOCGRAWPHYS(sizeof phys - 1), phys) <= 0)
        return false;

    const char *interface = strrchr(phys, '/');
    return interface && strcmp(interface, "/input2") == 0;
}

static int emit_key(int output, int key)
{
    const struct input_event events[] = {
        {.type = EV_KEY, .code = key, .value = 1},
        {.type = EV_SYN, .code = SYN_REPORT},
        {.type = EV_KEY, .code = key, .value = 0},
        {.type = EV_SYN, .code = SYN_REPORT}
    };
    ssize_t written;
    do {
        written = write(output, events, sizeof events);
    } while (written < 0 && errno == EINTR);
    if (written < 0) {
        perror("uinput write");
        return 1;
    }
    // Do not replay a partial sequence, which could send a second press.
    if ((size_t)written != sizeof events) {
        fprintf(stderr, "Short uinput write: %zd of %zu bytes\n", written, sizeof events);
        return 1;
    }
    return 0;
}

int translate_reports(int hid, int output)
{
    for (;;) {
        unsigned char data[64];
        ssize_t length = read(hid, data, sizeof data);
        if (length == 0) return 0;
        if (length < 0) {
            if (errno == EINTR) continue;
            // A detached hidraw device can report EIO before systemd stops us.
            if (errno == ENODEV || errno == EIO) return 0;
            perror("hidraw read");
            return 1;
        }
        int key = brightness_key(data, length);
        if (key && emit_key(output, key)) return 1;
    }
}
