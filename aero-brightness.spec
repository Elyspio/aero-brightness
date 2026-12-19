Name:           aero-brightness
Version:        1.0.1
Release:        1%{?dist}
Summary:        Screen brightness hotkeys for Gigabyte AERO keyboards
License:        MIT
URL:            https://github.com/elyspio/aero-brightness
Source0:        %{url}/releases/download/v%{version}/%{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  kernel-headers
BuildRequires:  make
BuildRequires:  systemd-rpm-macros
Requires:       systemd
Requires:       systemd-udev
%{?systemd_requires}
Requires(post): systemd-udev
Requires(post): coreutils
Requires(postun): systemd-udev

%description
Translate vendor HID reports from the Gigabyte 1044:7a3b keyboard into
standard Linux brightness keys via a virtual input device. The desktop
environment handles brightness changes. No external kernel module is needed.

%prep
%autosetup

%build
%make_build

%install
%make_install LIBEXECDIR=%{_libexecdir} UNITDIR=%{_unitdir} RULESDIR=%{_udevrulesdir} \
    SYSUSERSDIR=%{_sysusersdir} MODULESDIR=%{_modulesloaddir}

%check
%make_build check

# This template is started by udev, with no [Install] section or default
# instance. Leave any pre-existing manual unit under /etc alone.
%post
if [ -d /run/systemd/system ] && [ ! -e /etc/systemd/system/%{name}@.service ]; then
    systemctl daemon-reload || :
    udevadm control --reload || :
    if [ "$1" -eq 1 ]; then
        # Refresh only interface 02. A device already tagged by another rule
        # may need an explicit start. Bound the wait for a busy udev daemon.
        for hid in /sys/bus/hid/devices/0003:1044:7A3B.*; do
            [ -r "$hid/../bInterfaceNumber" ] && read -r iface < "$hid/../bInterfaceNumber" &&
                [ "$iface" = 02 ] || continue
            for dev in "$hid"/hidraw/hidraw*; do
                [ -d "$dev" ] || continue
                timeout 5s udevadm trigger --action=change --settle "$dev" || continue
                unit="%{name}@${dev##*hidraw}.service"
                wants=$(udevadm info -q property --property=SYSTEMD_WANTS --value "$dev") || continue
                case " $wants " in
                    *" $unit "*) systemctl start --no-block "$unit" || : ;;
                esac
            done
        done
    else
        systemctl try-restart '%{name}@*.service' || :
    fi
fi

%preun
if [ "$1" -eq 0 ] && [ -d /run/systemd/system ] && [ ! -e /etc/systemd/system/%{name}@.service ]; then
    systemctl stop '%{name}@*.service' || :
fi

%postun
if [ "$1" -eq 0 ] && [ -d /run/systemd/system ] && [ ! -e /etc/systemd/system/%{name}@.service ]; then
    udevadm control --reload || :
    for hid in /sys/bus/hid/devices/0003:1044:7A3B.*; do
        [ -r "$hid/../bInterfaceNumber" ] && read -r iface < "$hid/../bInterfaceNumber" &&
            [ "$iface" = 02 ] || continue
        udevadm trigger --action=change "$hid"/hidraw/hidraw* || :
    done
    systemctl reset-failed '%{name}@*.service' 2>/dev/null || :
fi

%files
%license LICENSE
%doc README.md
%{_libexecdir}/%{name}
%{_unitdir}/%{name}@.service
%{_udevrulesdir}/95-%{name}.rules
%{_sysusersdir}/%{name}.conf
%{_modulesloaddir}/%{name}.conf

%changelog
* Sat Dec 19 2026 elyspio <elyspio@users.noreply.github.com> - 1.0.1-1
- Keep hotkeys active after device changes and limit retries
- Use a dedicated service account and improve package lifecycle handling

* Sat Dec 19 2026 elyspio <elyspio@users.noreply.github.com> - 1.0.0-1
- Initial package for Gigabyte USB keyboard 1044:7a3b
