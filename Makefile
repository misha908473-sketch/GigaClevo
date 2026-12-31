SHELL := /bin/bash
.PHONY: test modules
test:
	mkdir -p .build
	TMPDIR="$(CURDIR)/.build" $(CC) -std=c11 -Wall -Werror tests/controller.c -o .build/controller
	.build/controller

modules:
	test -n "$(KDIR)"
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)/driver" modules

.PHONY: dist test-tcc
dist:
	tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner --mode=0644 \
	    -czf gigaclevo-0.1.tar.gz LICENSE driver/{Kbuild,dkms.conf} driver/*.h \
	    driver/clevo_acpi.c driver/clevo_wmi.c driver/tuxedo_keyboard.c \
	    driver/tuxedo_io/{Kbuild,tuxedo_io.c,tuxedo_io_ioctl.h} \
	    driver/tuxedo_compatibility_check/{Kbuild,tuxedo_compatibility_check.c,tuxedo_compatibility_check.h}

test-tcc:
	cd .build && sha256sum -c ../tests/tcc.sha256
	node tests/tcc.mjs
