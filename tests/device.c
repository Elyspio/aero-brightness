// SPDX-License-Identifier: MIT
// Linker wrappers keep this test independent of hardware and privileges.
#undef NDEBUG
#include <assert.h>
#include <errno.h>
#include <linux/hidraw.h>
#include <linux/input.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "device.h"

static struct hidraw_devinfo info = {BUS_USB, 0x1044, 0x7a3b};
static const char *phys = "usb-test/input2";
static unsigned long fail_ioctl;
static int reads, writes, read_error, write_error;
static const int keys[] = {KEY_BRIGHTNESSDOWN, KEY_BRIGHTNESSUP};

int __wrap_ioctl(int fd, unsigned long req, ...)
{
    assert(fd == 3);
    if (req == fail_ioctl) return -1;
    va_list args;
    va_start(args, req);
    if (req == HIDIOCGRAWINFO) {
        *va_arg(args, struct hidraw_devinfo *) = info;
    } else {
        assert(req == HIDIOCGRAWPHYS(255));
        strcpy(va_arg(args, char *), phys);
    }
    va_end(args);
    return 1;
}

ssize_t __wrap_read(int fd, void *buf, size_t size)
{
    assert(fd == 3 && size >= 4);
    switch (++reads) {
    case 1: errno = EINTR; return -1;
    case 2: case 3: case 4:
        memcpy(buf, (unsigned char[]){4, 0, 0, 0x7a + reads}, 4);
        return 4;
    default: errno = read_error; return read_error ? -1 : 0;
    }
}

ssize_t __wrap_write(int fd, const void *buf, size_t size)
{
    assert(fd == 4 && size == 4 * sizeof(struct input_event));
    if (++writes == 1) { errno = EINTR; return -1; }
    if (write_error < 0) return size / 2;
    if (write_error) { errno = write_error; return -1; }
    assert(writes <= 3);
    const struct input_event *ev = buf;
    for (int i = 0; i < 4; ++i) {
        assert(ev[i].type == (i % 2 ? EV_SYN : EV_KEY));
        assert(ev[i].code == (i % 2 ? SYN_REPORT : keys[writes - 2]));
        assert(ev[i].value == (i == 0));
    }
    return size;
}

static void check_io(int input, int output, int expected)
{
    reads = writes = 0;
    read_error = input;
    write_error = output;
    assert(translate_reports(3, 4) == expected);
    assert(writes == (output ? 2 : 3));
}

int main(void)
{
    assert(is_aero_keyboard(3));
    info.bustype = BUS_VIRTUAL; assert(!is_aero_keyboard(3));
    info.bustype = BUS_USB;
    info.vendor++; assert(!is_aero_keyboard(3)); info.vendor--;
    info.product++; assert(!is_aero_keyboard(3)); info.product--;
    fail_ioctl = HIDIOCGRAWINFO; assert(!is_aero_keyboard(3));
    fail_ioctl = HIDIOCGRAWPHYS(255); assert(!is_aero_keyboard(3));
    fail_ioctl = 0;
    phys = "usb-test/input20"; assert(!is_aero_keyboard(3));
    phys = "input2"; assert(!is_aero_keyboard(3));

    check_io(0, 0, 0);
    check_io(ENODEV, 0, 0);
    check_io(EIO, 0, 0);
    check_io(EBADF, 0, 1);
    check_io(0, EIO, 1);
    check_io(0, -1, 1);
    puts("HID validation, input events, interruptions and failures passed.");
}
