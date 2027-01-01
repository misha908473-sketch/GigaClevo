<h1 align="center">⚡ VIBE CODED / ВАЙБ-КОД ⚡</h1>
<p align="center"><strong>English</strong> · <a href="README.ru.md">🇷🇺 Русский</a></p>

# GigaClevo 0.4

**A symbiosis of clevo-drivers and gigactl for the original TUXEDO Control Center.**

✅ Tested on **GIGABYTE G6 KF** with Arch Linux.

GigaClevo is a Linux DKMS driver that provides RGB keyboard lighting, fan control and hardware monitoring for Clevo-based Gigabyte notebooks.

## How it works

- **clevo-drivers** provides ACPI/WMI hardware control and the Linux interfaces used by TUXEDO Control Center.
- **gigactl** provides the reverse-engineered EC protocol for reading temperatures, RPM and PWM, plus optional direct RGB control.
- **GigaClevo** combines these capabilities in one driver. Fans use ACPI, RGB uses ACPI by default, and the Linux LED and hwmon interfaces work with unmodified TCC.

## Features

- Seamless RGB lighting from boot to desktop, with automatic color persistence and no white flash on the tested G6 KF.
- RGB calibration profiles for more natural colors.
- Independent CPU/GPU fan control, temperature and RPM monitoring through TCC.
- Firmware automatic cooling on detected sensor or communication errors.

For the best experience, install the original [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center). It provides the graphical lighting settings and fan curves. Basic Linux interfaces and firmware automatic cooling are available without TCC; standalone use has not been fully tested.

## Download

[Latest release and checksums](https://github.com/misha908473-sketch/GigaClevo/releases/latest)

| Distribution | Install package |
|---|---|
| Arch Linux x86_64 | `sudo pacman -U ./gigaclevo-dkms-0.4-2-x86_64.pkg.tar.zst` |
| Debian amd64 | `sudo apt install ./gigaclevo-dkms_0.4-2_amd64.deb` |
| Fedora x86_64 | `sudo dnf install ./gigaclevo-dkms-0.4-2.fc.x86_64.rpm` |

Install DKMS and matching kernel headers. Back up your working driver, stop TCC before updating and remove conflicting manually installed modules. Run `dkms status` before rebooting; it must show GigaClevo installed for your kernel. Secure Boot may require module signing. A previously tested Arch package is available for rollback.

All three current packages were built and tested with simulated hardware. Installation on Debian/Fedora and hardware validation of this revised release are pending.

## Build from source (other Linux distributions)

Requirements: x86_64 Linux, Git, GCC, GNU Make, DKMS, matching kernel headers,
and a running systemd for automatic RGB persistence. Stop TCC and remove any
conflicting Clevo/TUXEDO driver modules using their original installation method
before installing.

```sh
git clone https://github.com/misha908473-sketch/GigaClevo.git
cd GigaClevo
make test
make modules KDIR="/lib/modules/$(uname -r)/build"
```

This compiles the five kernel modules locally. To install through DKMS
and get automatic rebuilding on kernel updates:

```sh
make dist
mkdir -p .build/manual-install
tar -xzf gigaclevo-0.4-2.tar.gz -C .build/manual-install

sudo install -d /usr/src/gigaclevo-0.4-2
sudo cp -R .build/manual-install/driver/. /usr/src/gigaclevo-0.4-2/
sudo dkms add -m gigaclevo -v 0.4-2
sudo dkms install -m gigaclevo -v 0.4-2

sudo install -Dm755 gigaclevo /usr/bin/gigaclevo
```

For automatic RGB persistence on systemd distributions, install the provided
service and CLI at the path expected by the service:

```sh
sudo install -Dm644 gigaclevo-rgb.service /etc/systemd/system/gigaclevo-rgb.service
sudo systemctl daemon-reload
sudo systemctl enable gigaclevo-rgb.service
dkms status
```

The DKMS version includes the package revision internally. Verify that all
modules were installed for your kernel before rebooting. On Secure Boot systems
you may need to sign the modules. TCC is recommended for the graphical controls.

## Useful commands

- `gigaclevo status` — live hardware and RGB status.
- `gigaclevo rgb-profile` — active calibration profile.
- `sudo gigaclevo rgb-profile balanced` — select the balanced profile; clevo and native are also available.

Standard color changes and persistence work automatically in TCC. For development, run `make test` and `make modules KDIR=/path/to/kernel/headers`.

## Credits

[tuxedo-drivers](https://gitlab.com/tuxedocomputers/development/packages/tuxedo-drivers) · [clevo-drivers](https://github.com/nick42d/clevo-drivers) · [gigactl](https://github.com/smairio/gigactl) · [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center)

GPL-2.0-or-later. See [LICENSE](LICENSE).
