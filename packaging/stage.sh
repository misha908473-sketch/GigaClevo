#!/bin/bash
set -eu
archive=$1
target=$2
work=$(mktemp -d "$PWD/.build/package-stage.XXXXXX")
tar -xzf "$archive" -C "$work"
source "$work/driver/dkms.conf"
install -d "$target/usr/src/gigaclevo-$PACKAGE_VERSION"
cp -R "$work/driver/." "$target/usr/src/gigaclevo-$PACKAGE_VERSION/"
install -Dm755 "$work/gigaclevo" "$target/usr/bin/gigaclevo"
install -Dm644 "$work/gigaclevo-rgb.service" "$target/usr/lib/systemd/system/gigaclevo-rgb.service"
install -d "$target/usr/lib/systemd/system/multi-user.target.wants"
ln -s ../gigaclevo-rgb.service "$target/usr/lib/systemd/system/multi-user.target.wants/gigaclevo-rgb.service"
install -Dm644 "$work/LICENSE" "$target/usr/share/doc/gigaclevo-dkms/copyright"
