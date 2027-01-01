pkgname=gigaclevo-dkms
pkgver=0.4
pkgrel=2
pkgdesc="Clevo ACPI and TCC PWM driver for Gigabyte G6 KF"
arch=('x86_64')
license=('GPL-2.0-or-later')
depends=('dkms' 'bash' 'systemd')
provides=("tuxedo-drivers-dkms=4.25.0" 'tuxedo-keyboard' 'tuxedo-io' 'clevo-acpi' 'clevo-wmi')
conflicts=('clevo-drivers-dkms-git' 'clevo-drivers-dkms' 'tuxedo-drivers-dkms' 'tuxedo-keyboard-dkms')
source=("gigaclevo-${pkgver}-${pkgrel}.tar.gz")
sha256sums=('c50e779e120e174467e0ca7e8d321ec8eaf8576a0988546217b265900ceb719d')

package() {
    local target="$pkgdir/usr/src/gigaclevo-$pkgver-$pkgrel"
    install -d "$target"
    cp -R "$srcdir/driver/." "$target/"
    install -Dm644 "$srcdir/LICENSE" "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
    install -Dm755 "$srcdir/gigaclevo" "$pkgdir/usr/bin/gigaclevo"
    install -Dm644 "$srcdir/gigaclevo-rgb.service" "$pkgdir/usr/lib/systemd/system/gigaclevo-rgb.service"
    install -d "$pkgdir/usr/lib/systemd/system/multi-user.target.wants"
    ln -s ../gigaclevo-rgb.service "$pkgdir/usr/lib/systemd/system/multi-user.target.wants/gigaclevo-rgb.service"
}
