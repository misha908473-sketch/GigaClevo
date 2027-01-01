#!/bin/bash
set -eu
version=0.4-2
root=$(mktemp -d "$PWD/.build/deb-stage.XXXXXX")
bash packaging/stage.sh "gigaclevo-$version.tar.gz" "$root"
install -d "$root/DEBIAN"
cat > "$root/DEBIAN/control" <<CONTROL
Package: gigaclevo-dkms
Version: $version
Architecture: amd64
Maintainer: GigaClevo contributors
Depends: dkms, bash, systemd
Recommends: linux-headers-amd64
Conflicts: tuxedo-drivers, tuxedo-drivers-dkms, clevo-drivers-dkms, clevo-drivers-dkms-git
Provides: tuxedo-drivers
Section: kernel
Priority: optional
Description: GigaClevo DKMS driver for Gigabyte G6 KF
 TUXEDO Control Center compatible ACPI fan control and RGB keyboard lighting.
CONTROL
cat > "$root/DEBIAN/postinst" <<SCRIPT
#!/bin/sh
set -e
if [ "\$1" = configure ]; then
    if [ -z "\$(dkms status -m gigaclevo -v $version)" ]; then
        dkms add -m gigaclevo -v $version
    fi
    dkms install -m gigaclevo -v $version
fi
SCRIPT
cat > "$root/DEBIAN/prerm" <<SCRIPT
#!/bin/sh
set -e
case "\$1" in
    remove|upgrade|deconfigure)
        if [ -n "\$(dkms status -m gigaclevo -v $version)" ]; then
            dkms remove -m gigaclevo -v $version --all
        fi
        ;;
esac
SCRIPT
chmod 755 "$root/DEBIAN/postinst" "$root/DEBIAN/prerm"
dpkg-deb --root-owner-group --build "$root" "gigaclevo-dkms_${version}_amd64.deb"
