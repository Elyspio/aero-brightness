#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
rule=packaging/95-aero-brightness.rules
unit=packaging/aero-brightness@.service
grep -q '^ACTION!="remove", SUBSYSTEM=="hidraw",' "$rule"
grep -Fq 'TAG+="systemd", ENV{SYSTEMD_WANTS}+="aero-brightness@%n.service"' "$rule"
grep -qx 'StartLimitIntervalSec=60s' "$unit"
grep -qx 'StartLimitBurst=5' "$unit"
grep -qx 'RestartPreventExitStatus=2' "$unit"
if command -v udevadm >/dev/null; then
    udevadm verify "$rule"
    # Exercise the actual rules engine on matching hardware, without live events.
    for dev in /sys/bus/hid/devices/0003:1044:7A3B.*/hidraw/hidraw*; do
        [ -d "$dev" ] || continue
        [ "$(udevadm info -q property --property=ID_USB_INTERFACE_NUM --value "$dev")" = 02 ] || continue
        for action in add change; do
            result=$(udevadm test --extra-rules-dir="$PWD/packaging" --action="$action" "$dev" 2>&1)
            echo "$result" | grep -Eq 'CURRENT_TAGS=.*:systemd:'
            echo "$result" | grep -Fq "aero-brightness@${dev##*hidraw}.service"
        done
    done
fi
