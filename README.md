<h1 align="center">⚡ VIBE CODED / ВАЙБ-КОД ⚡</h1>
<p align="center"><strong>English</strong> · <a href="README.ru.md">🇷🇺 Русский</a></p>

# GigaClevo 0.4

**A symbiosis of clevo-drivers and gigactl for the original TUXEDO Control Center.**

✅ Tested on **GIGABYTE G6 KF** with Arch Linux (0.4-1).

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

| Distribution | Install package 0.4-2 |
|---|---|
| Arch Linux x86_64 | `sudo pacman -U ./gigaclevo-dkms-0.4-2-x86_64.pkg.tar.zst` |
| Debian amd64 | `sudo apt install ./gigaclevo-dkms_0.4-2_amd64.deb` |
| Fedora x86_64 | `sudo dnf install ./gigaclevo-dkms-0.4-2.fc.x86_64.rpm` |

Install DKMS and matching kernel headers. Back up your working driver, stop TCC before updating and remove conflicting manually installed modules. Run `dkms status` before rebooting; it must show GigaClevo installed for your kernel. Secure Boot may require module signing. The tested Arch 0.4-1 package is available for rollback.

All three 0.4-2 packages were built and tested with simulated hardware. Installation on Debian/Fedora and hardware validation of this revised release are pending.

## Useful commands

- `gigaclevo status` — live hardware and RGB status.
- `gigaclevo rgb-profile` — active calibration profile.
- `sudo gigaclevo rgb-profile balanced` — select the balanced profile; clevo and native are also available.

Standard color changes and persistence work automatically in TCC. For development, run `make test` and `make modules KDIR=/path/to/kernel/headers`.

## Credits

[tuxedo-drivers](https://gitlab.com/tuxedocomputers/development/packages/tuxedo-drivers) · [clevo-drivers](https://github.com/nick42d/clevo-drivers) · [gigactl](https://github.com/smairio/gigactl) · [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center)

GPL-2.0-or-later. See [LICENSE](LICENSE).
