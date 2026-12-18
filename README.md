# aero-brightness

Use **Fn + F3** and **Fn + F4** to lower and raise screen brightness on a
Gigabyte AERO 15-WA running Linux. This small C service translates two
vendor-specific USB HID reports into standard Linux key events. Your
desktop controls the brightness steps and on-screen indicator.

## Compatibility

- Tested hardware: Gigabyte AERO 15-WA, keyboard **1044:7a3b**, USB interface **02**.
- Tested desktop: Fedora 45 x86_64, KDE Plasma on Wayland.
- Requires systemd, udev, hidraw and uinput. No out-of-tree module or change
  to Secure Boot is needed.

Check the keyboard with `lsusb -d 1044:7a3b`. If your laptop has a different
USB ID, verify its reports before changing the rule. If the desktop's
brightness slider does not work, resolve that issue first. This service
only supplies the key events. It does not control keyboard backlighting.

## Install on Fedora

For a release, download the binary RPM for your Fedora version and architecture.
Use the following command from the download directory for Fedora 45.

```sh
sudo dnf install ./aero-brightness-1.0.0-1.fc45.x86_64.rpm
systemctl status 'aero-brightness@*.service'
```

The local build is unsigned. Build from the source below if you prefer.
The package asks udev to detect the keyboard at installation. At boot and
on reconnect, udev starts one systemd instance per matching interface.
There is no fixed hidraw number and no need to enable the template manually.

### Migrating from the original manual installation

The manual files in `/etc` override the RPM. Installing the RPM leaves
them in place. To switch, install the RPM first, then run the commands
below **only if both files are from the original manual setup**. Review
any local changes first. This backs up the overrides and leaves the old
program and source under `/usr/local` untouched.

```sh
rpm -q aero-brightness &&
backup=$(sudo mktemp -d /root/aero-brightness.XXXXXXXX) &&
echo "Backup: $backup" &&
sudo mv /etc/systemd/system/aero-brightness@.service "$backup/" &&
sudo mv /etc/udev/rules.d/95-aero-brightness.rules "$backup/" &&
sudo systemctl daemon-reload &&
sudo udevadm control --reload &&
sudo systemctl try-restart 'aero-brightness@*.service'
```

Reboot if the old service was stopped. Check the active instance with
`systemctl status 'aero-brightness@*.service'`. Its executable should
now be `/usr/libexec/aero-brightness`. To revert, restore both files
to their original paths, reload systemd and udev and restart the instance.

## Build and test

From a checkout or the unpacked source tarball on Fedora, run

```sh
sudo dnf install gcc make kernel-headers rpm-build systemd-rpm-macros
make check
make rpm
(cd dist && sha256sum -c SHA256SUMS)
sudo dnf install ./dist/aero-brightness-1.0.0-*.$(uname -m).rpm
```

The build runs as a regular user. The tests cover all 65,536 combinations
of report ID and key code and reject invalid packet lengths. They need no
keyboard access. The `dist/` directory contains the binary RPM, source RPM,
source archive and checksums. Use `make clean` before changing Fedora
targets. To rebuild just the source RPM, use `rpmbuild --rebuild FILE.src.rpm`
with the same dependencies.

## How it works

1. The udev rule matches USB ID `1044:7a3b`, interface `02` and the
   `hid-generic` driver. It asks systemd to start `aero-brightness@N.service`
   for the corresponding `/dev/hidrawN`.
2. The service opens that device read-only and opens `/dev/uinput`.
   It drops supplementary groups and switches to UID/GID 65534 before
   reading reports. The unit restricts device access and networking.
3. For a four-byte report with ID `0x04`, the last byte `0x7d` produces
   `KEY_BRIGHTNESSDOWN` and `0x7e` produces `KEY_BRIGHTNESSUP`.
   Other reports are ignored. The service logs errors only.
4. A virtual input device named `AERO screen brightness keys` emits a
   press and release. The desktop handles each event like a media key.

The key codes were identified using the [aerofnkeys driver by jaytohe](https://github.com/jaytohe/aerofnkeys/blob/main/fn_keys_mod.c#L17-L30).
This project implements the translation in user space.

## Troubleshooting and removal

```sh
systemctl list-units --all 'aero-brightness@*.service'
journalctl -b -u 'aero-brightness@*.service'
grep -A 6 'AERO screen brightness keys' /proc/bus/input/devices
```

If a key changes brightness twice, check for another hotkey translator or
native driver. To uninstall, run `sudo dnf remove aero-brightness`.

## License

[MIT](LICENSE) © 2026 elyspio
