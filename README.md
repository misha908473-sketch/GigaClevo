<h1 align="center">⚡ VIBE CODED / ВАЙБ-КОД ⚡</h1>

<p align="center"><strong>English</strong> · <a href="README.ru.md">🇷🇺 Русский</a></p>

# GigaClevo 0.4

**A symbiosis of clevo-drivers and gigactl, with native TUXEDO Control Center support.**

> ✅ **GIGABYTE G6 KF — working on real hardware.** The owner confirmed GigaClevo 0.4-1 preserves the selected keyboard color throughout boot, with no white flash, and remembers subsequent color changes automatically.

GigaClevo is an experimental Linux DKMS driver that integrates Clevo ACPI/WMI control, gigactl's EC telemetry and RGB protocol, and the original TUXEDO Control Center (TCC). The current 0.4-2 revision keeps ACPI fan control and removes experimental direct EC fan writes.

## Benefits

- **Seamless keyboard lighting from boot to desktop** — no white flash during Linux startup on the tested G6 KF.
- RGB and brightness controlled by original TCC. Automatically remembers the last explicitly selected color.
- Three RGB calibration profiles: Clevo, balanced, and native.
- TCC fan curves, independent CPU/GPU cooling, actual temperature, RPM and PWM readings.
- Watchdog requests firmware fan control on thermal or communication faults.
- Standard Linux LED and hwmon interfaces. No TCC patches or separate gigactl daemon required.

Tested model: Gigabyte G6 KF (single-zone RGB, CLV0001). Other models have not been validated. GigaClevo 0.4-1 was tested by the owner on Arch Linux. The 0.4-2 packages were built and checked for identical driver payloads; installation on Debian and Fedora and physical testing of the revised release are pending.

## Recommended companion: TUXEDO Control Center

The driver can expose Linux RGB and sensor interfaces while the firmware
handles automatic cooling without TCC. For the best experience, install
the original [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center)
to select RGB colors, lighting profiles and custom fan curves through a
graphical interface. Standalone operation has not been tested end-to-end;
the verified G6 KF setup uses TCC.

## Downloads and installation

Download the packages and SHA256SUMS-0.4-2 from [Releases](https://github.com/misha908473-sketch/GigaClevo/releases).

| Distribution | Package | Install |
|---|---|---|
| Arch Linux x86_64 | gigaclevo-dkms-0.4-2-x86_64.pkg.tar.zst | `sudo pacman -U ./gigaclevo-dkms-0.4-2-x86_64.pkg.tar.zst` |
| Debian amd64 | gigaclevo-dkms_0.4-2_amd64.deb | `sudo apt install ./gigaclevo-dkms_0.4-2_amd64.deb` |
| Fedora x86_64 | gigaclevo-dkms-0.4-2.fc.x86_64.rpm | `sudo dnf install ./gigaclevo-dkms-0.4-2.fc.x86_64.rpm` |

You need DKMS and matching kernel headers (Arch linux-headers or the corresponding kernel headers, Debian linux-headers for your kernel, Fedora kernel-devel). Back up your currently working driver package. Stop TCC before updating. Remove any conflicting manually installed Clevo/TUXEDO modules using their original installation method. Keep the original TCC application.

After installation, run `dkms status` and confirm that GigaClevo 0.4-2 is installed for your kernel before rebooting. Secure Boot configurations may require module signing. The RGB persistence service starts automatically on boot. Choose your color in TCC.

On Arch, roll back to the previously working 0.4-1 package with `sudo pacman -U ./gigaclevo-dkms-0.4-1-x86_64.pkg.tar.zst`, verify DKMS, and reboot. Remove the obsolete `clevo_acpi.direct_fans` parameter if you previously added it.

## Useful commands

| Command | Purpose |
|---|---|
| `gigaclevo status` | Read temperatures, RPM, PWM, watchdog, TCC ownership, RGB status |
| `gigaclevo rgb-profile` | Show the current RGB calibration |
| `sudo gigaclevo rgb-profile clevo` | Neutral white with Clevo correction (default) |
| `sudo gigaclevo rgb-profile balanced` | Intermediate correction |
| `sudo gigaclevo rgb-profile native` | Full native RGB range |
| `gigaclevo boot-effect` | Check whether the firmware reports support for the boot effect |
| `sudo gigaclevo boot-effect override` / `default` | Send a firmware effect request (experimental, optional) |

Regular RGB changes and persistence require no terminal commands. The boot-effect request only confirms delivery to ACPI. Firmware behavior before Linux loads is hardware dependent; the driver does not program arbitrary persistent BIOS colors.

Fan control uses Clevo ACPI exclusively. Telemetry still uses the documented EC registers. TCC displays the percentage of RPM relative to its configured maximum; the CLI shows actual PWM and RPM. The temporary minimum manual speed is 64/255 for safety; the 6000 RPM scale is uncalibrated. Avoid concurrent EC-writing utilities.

An experimental direct RGB backend can be selected temporarily with kernel parameter `clevo_acpi.direct_rgb=1`. ACPI RGB is the default.

## Development

```sh
make test
make test-tcc
make modules KDIR=/path/to/prepared/kernel/headers
make dist
```

The test suite uses simulated EC and sysfs, plus original TCC 3.2.0 PWM classes. Download the two FanControl classes into .build as described in the [Russian technical documentation](README.ru.md) to run make test-tcc. DKMS modules were compiled against Linux 6.12.117 headers. Packages contain source and build on the target kernel.

Arch packaging uses PKGBUILD. Debian and Fedora packaging are in packaging/. The 0.4-2 source archive includes module sources and the RGB persistence service.

## Credits and license

GigaClevo is based on [tuxedo-drivers v4.25.0](https://gitlab.com/tuxedocomputers/development/packages/tuxedo-drivers), inspired by [clevo-drivers](https://github.com/nick42d/clevo-drivers), and implements the published [gigactl EC protocol](https://github.com/smairio/gigactl/blob/main/docs/PROTOCOL.md). It works with [TUXEDO Control Center](https://github.com/tuxedocomputers/tuxedo-control-center).

GPL-2.0-or-later. See [LICENSE](LICENSE).
