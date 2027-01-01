Name:           gigaclevo-dkms
Version:        0.4
Release:        2%{?dist}
Summary:        GigaClevo DKMS driver for Gigabyte G6 KF
License:        GPL-2.0-or-later
URL:            https://github.com/misha908473-sketch/GigaClevo
Source0:        gigaclevo-0.4-2.tar.gz
Requires:       dkms, bash, systemd, kernel-devel
Requires(posttrans): dkms
Requires(preun): dkms
Conflicts:      tuxedo-drivers, tuxedo-drivers-dkms, clevo-drivers-dkms, clevo-drivers-dkms-git
Provides:       tuxedo-drivers
BuildArch:      x86_64

%description
TUXEDO Control Center compatible ACPI fan control and RGB keyboard lighting for Gigabyte G6 KF.

%prep
%setup -q -c -T
tar -xzf %{SOURCE0}

%install
mkdir -p %{buildroot}/usr/src/gigaclevo-0.4-2
cp -R driver/. %{buildroot}/usr/src/gigaclevo-0.4-2/
install -Dm755 gigaclevo %{buildroot}/usr/bin/gigaclevo
install -Dm644 gigaclevo-rgb.service %{buildroot}/usr/lib/systemd/system/gigaclevo-rgb.service
mkdir -p %{buildroot}/usr/lib/systemd/system/multi-user.target.wants
ln -s ../gigaclevo-rgb.service %{buildroot}/usr/lib/systemd/system/multi-user.target.wants/gigaclevo-rgb.service
install -Dm644 LICENSE %{buildroot}/usr/share/licenses/gigaclevo-dkms/LICENSE

%posttrans
if [ -z "$(dkms status -m gigaclevo -v 0.4-2)" ]; then
    dkms add -m gigaclevo -v 0.4-2
fi
dkms install -m gigaclevo -v 0.4-2

%preun
if [ -n "$(dkms status -m gigaclevo -v 0.4-2)" ]; then
    dkms remove -m gigaclevo -v 0.4-2 --all
fi

%files
/usr/src/gigaclevo-0.4-2
/usr/bin/gigaclevo
/usr/lib/systemd/system/gigaclevo-rgb.service
/usr/lib/systemd/system/multi-user.target.wants/gigaclevo-rgb.service
%license /usr/share/licenses/gigaclevo-dkms/LICENSE
