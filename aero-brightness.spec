Name:           aero-brightness
Version:        1.0.0
Release:        1%{?dist}
Summary:        Screen brightness hotkeys for Gigabyte AERO keyboards
License:        MIT
URL:            https://github.com/elyspio/aero-brightness
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  kernel-headers
BuildRequires:  make
BuildRequires:  systemd-rpm-macros
Requires:       systemd
Requires:       systemd-udev
Requires(posttrans): grep

%description
Translate vendor HID reports from the Gigabyte 1044:7a3b keyboard into
standard Linux brightness keys through uinput. The desktop environment
handles brightness changes. No external kernel module is needed.

%prep
%autosetup

%build
%make_build

%install
%make_install LIBEXECDIR=%{_libexecdir} UNITDIR=%{_unitdir} RULESDIR=%{_udevrulesdir}

%check
%make_build check

# This template is started by udev, with no [Install] section or default
# instance. Leave any pre-existing manual unit under /etc alone.
%posttrans
if [ -d /run/systemd/system ] && [ ! -e /etc/systemd/system/%{name}@.service ]; then
    systemctl daemon-reload || :
    systemctl try-restart '%{name}@*.service' || :
    udevadm control --reload || :
    for hid in /sys/bus/hid/devices/0003:1044:7A3B.*; do
        [ -r "$hid/../bInterfaceNumber" ] && read -r iface < "$hid/../bInterfaceNumber" &&
            [ "$iface" = 02 ] || continue
        for dev in "$hid"/hidraw/hidraw*; do
            [ -d "$dev" ] || continue
            udevadm trigger --action=add --settle "$dev" || continue
            # Reinstalling on an already active device may not re-run SYSTEMD_WANTS.
            unit="%{name}@${dev##*hidraw}.service"
            if udevadm info -q property -p "$dev" | grep -Fxq "SYSTEMD_WANTS=$unit"; then
                systemctl start --no-block "$unit" || :
            fi
        done
    done
fi

%preun
if [ "$1" -eq 0 ] && [ -d /run/systemd/system ] && [ ! -e /etc/systemd/system/%{name}@.service ]; then
    systemctl stop '%{name}@*.service' || :
fi

%files
%license LICENSE
%doc README.md
%{_libexecdir}/%{name}
%{_unitdir}/%{name}@.service
%{_udevrulesdir}/95-%{name}.rules

%changelog
* Sat Dec 19 2026 elyspio - 1.0.0-1
- Initial package for Gigabyte USB keyboard 1044:7a3b
