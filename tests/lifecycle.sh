#!/bin/sh
# SPDX-License-Identifier: MIT
# Replay the built scriptlets with a temporary sysfs tree and fake service tools.
set -eu
rpmfile=${1:?pass the path to a binary RPM}
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
mkdir -p "$root/run/systemd/system" "$root/etc/systemd/system" "$root/bin"
mkdir -p "$root/sys/bus/hid/devices/0003:1044:7A3B.0001/hidraw/hidraw12"
echo 02 >"$root/sys/bus/hid/devices/bInterfaceNumber"

cat > "$root/bin/systemctl" <<'SH'
#!/bin/sh
echo "systemctl $*" >>"$LOG"
SH
cat > "$root/bin/udevadm" <<'SH'
#!/bin/sh
echo "udevadm $*" >>"$LOG"
if [ "$1" = info ]; then
    echo "other.service aero-brightness@12.service last.service"
fi
SH
chmod +x "$root/bin/"*
export PATH="$root/bin:$PATH" LOG="$root/calls"
for phase in POSTIN PREUN POSTUN; do
    rpm -qp --qf "%{$phase}" "$rpmfile" > "$root/original"
    sed -e "s|/run/systemd/|$root/run/systemd/|g" \
        -e "s|/etc/systemd/|$root/etc/systemd/|g" \
        -e "s|/sys/bus/|$root/sys/bus/|g" "$root/original" > "$root/$phase"
    if command -v shellcheck >/dev/null; then
        shellcheck -s sh "$root/$phase"
    fi
done

sh "$root/POSTIN" 1
grep -qx 'systemctl start --no-block aero-brightness@12.service' "$LOG"
: > "$LOG"
sh "$root/POSTIN" 2
sh "$root/PREUN" 1
sh "$root/POSTUN" 1
grep -q '^systemctl try-restart ' "$LOG"
if grep -Eq '^systemctl (start|stop|reset-failed) |^udevadm trigger ' "$LOG"; then exit 1; fi
: > "$LOG"
sh "$root/PREUN" 0
sh "$root/POSTUN" 0
grep -q '^systemctl stop ' "$LOG"
grep -q '^udevadm trigger --action=change ' "$LOG"
grep -q '^systemctl reset-failed ' "$LOG"

: > "$LOG"
touch "$root/etc/systemd/system/aero-brightness@.service"
sh "$root/POSTIN" 1
sh "$root/PREUN" 0
sh "$root/POSTUN" 0
test ! -s "$LOG"
echo 'RPM install, upgrade, removal and manual overrides passed.'
