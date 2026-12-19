// SPDX-License-Identifier: MIT
// Open only the special keys interface and uinput. Drop privileges before reading.
#include <fcntl.h>
#include <grp.h>
#include <linux/uinput.h>
#include <pwd.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "device.h"

static int drop_privileges(void)
{
    struct passwd *account = getpwnam("aero-brightness");
    if (!account || !account->pw_gid || !account->pw_uid) {
        fputs("Missing or invalid aero-brightness system account\n", stderr);
        return 1;
    }
    if (setgroups(0, NULL) || setgid(account->pw_gid) || setuid(account->pw_uid)) {
        perror("drop privileges");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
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
    if (drop_privileges()) return 2;
    if (!is_aero_keyboard(hid)) {
        fputs("Unexpected HID interface\n", stderr);
        return 2;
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
    return translate_reports(hid, output);
}
