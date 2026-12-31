pkgname=gigaclevo-dkms
pkgver=0.1
pkgrel=1
pkgdesc="Clevo ACPI and TCC PWM driver for Gigabyte G6 KF"
arch=('x86_64')
license=('GPL-2.0-or-later')
depends=('dkms')
provides=("tuxedo-drivers-dkms=4.25.0" 'tuxedo-keyboard' 'tuxedo-io' 'clevo-acpi' 'clevo-wmi')
conflicts=('clevo-drivers-dkms-git' 'clevo-drivers-dkms' 'tuxedo-drivers-dkms' 'tuxedo-keyboard-dkms')
source=("gigaclevo-${pkgver}.tar.gz")
sha256sums=('4449203163e1b420b05ae5c5603e172cdcb78d3d9b80585b8f0c810de4c93c30')

package() {
    local target="$pkgdir/usr/src/gigaclevo-$pkgver"
    install -d "$target"
    cp -R "$srcdir/driver/." "$target/"
    install -Dm644 "$srcdir/LICENSE" "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
}
