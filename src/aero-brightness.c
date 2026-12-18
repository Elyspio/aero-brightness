// SPDX-License-Identifier: MIT
// Gigabyte AERO 15-WA, USB 1044:7a3b, interface 02.
// Open only the special keys interface and uinput, drop privileges before reading.
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <linux/hidraw.h>
#include <linux/uinput.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "report.h"

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    int hid = open(argv[1], O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (hid < 0) {
        perror("open hidraw");
        return 1;
    }
    int output = open("/dev/uinput", O_WRONLY | O_CLOEXEC);
    if (output < 0) {
        perror("open uinput");
        return 1;
    }
    if (setgroups(0, NULL) || setgid(65534) || setuid(65534)) {
        perror("drop privileges");
        return 1;
    }
    struct hidraw_devinfo info = {0};
    char phys[256] = {0};
    if (ioctl(hid, HIDIOCGRAWINFO, &info) < 0 || info.bustype != BUS_USB ||
        info.vendor != 0x1044 || info.product != 0x7a3b ||
        ioctl(hid, HIDIOCGRAWPHYS(sizeof phys - 1), phys) <= 0 ||
        !strrchr(phys, '/') || strcmp(strrchr(phys, '/'), "/input2") != 0) {
        fputs("Unexpected HID interface\n", stderr);
        return 1;
    }
    struct uinput_setup setup = {
        .id = {.bustype = BUS_VIRTUAL, .version = 1},
        .name = "AERO screen brightness keys"
    };
    if (ioctl(output, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(output, UI_SET_KEYBIT, KEY_BRIGHTNESSDOWN) < 0 ||
        ioctl(output, UI_SET_KEYBIT, KEY_BRIGHTNESSUP) < 0 ||
        ioctl(output, UI_DEV_SETUP, &setup) < 0 ||
        ioctl(output, UI_DEV_CREATE) < 0) {
        perror("uinput setup");
        return 1;
    }
    for (;;) {
        unsigned char data[64];
        ssize_t length = read(hid, data, sizeof data);
        if (length < 0 && errno == EINTR) continue;
        // A detached hidraw device may report EIO before systemd stops us.
        if (length == 0 || (length < 0 && (errno == ENODEV || errno == EIO)))
            return 0;
        if (length < 0) {
            perror("hidraw read");
            return 1;
        }
        int key = brightness_key(data, length);
        if (!key) continue;
        struct input_event events[] = {
            {.type = EV_KEY, .code = key, .value = 1},
            {.type = EV_SYN, .code = SYN_REPORT},
            {.type = EV_KEY, .code = key, .value = 0},
            {.type = EV_SYN, .code = SYN_REPORT}
        };
        if (write(output, events, sizeof events) != sizeof events) {
            perror("uinput write");
            return 1;
        }
    }
}
