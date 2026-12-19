NAME := aero-brightness
VERSION := $(shell awk '/^Version:/ {print $$2}' $(NAME).spec)
ARCHIVE := $(NAME)-$(VERSION)
SOURCES := LICENSE README.md Makefile $(NAME).spec src/aero-brightness.c src/device.c \
           src/device.h src/report.h tests/report.c tests/device.c tests/packaging.sh tests/lifecycle.sh \
           packaging/$(NAME)@.service packaging/95-$(NAME).rules \
           packaging/$(NAME).sysusers packaging/$(NAME).modules
LIBEXECDIR ?= /usr/libexec
UNITDIR ?= /usr/lib/systemd/system
RULESDIR ?= /usr/lib/udev/rules.d
SYSUSERSDIR ?= /usr/lib/sysusers.d
MODULESDIR ?= /usr/lib/modules-load.d
INSTALL ?= install
CFLAGS ?= -O2 -g -fstack-protector-strong -fPIE -D_FORTIFY_SOURCE=3
LDFLAGS ?= -pie -Wl,-z,relro,-z,now
WARN := -Wall -Wextra -Wformat=2
TOP := $(CURDIR)/build/rpmbuild

.PHONY: all install check dist rpm release clean
all: build/$(NAME)

build/$(NAME): src/aero-brightness.c src/device.c src/device.h src/report.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(LDFLAGS) -o $@ $(filter %.c,$^)

build/test-report: tests/report.c src/report.h
	mkdir -p build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARN) $(LDFLAGS) -o $@ $<

build/test-device: tests/device.c src/device.c src/device.h src/report.h
	mkdir -p build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARN) $(LDFLAGS) -o $@ $(filter %.c,$^) \
		-Wl,--wrap=ioctl,--wrap=read,--wrap=write

check: all build/test-report build/test-device
	./build/test-report
	./build/test-device 2> build/errors.log
	grep -q '^Short uinput write:' build/errors.log
	@status=0; ./build/$(NAME) || status=$$?; test "$$status" = 2
	sh tests/packaging.sh

install: all
	$(INSTALL) -Dm755 build/$(NAME) $(DESTDIR)$(LIBEXECDIR)/$(NAME)
	sed 's|^ExecStart=/usr/libexec/|ExecStart=$(LIBEXECDIR)/|' packaging/$(NAME)@.service >build/$(NAME)@.service
	$(INSTALL) -Dm644 build/$(NAME)@.service $(DESTDIR)$(UNITDIR)/$(NAME)@.service
	$(INSTALL) -Dm644 packaging/95-$(NAME).rules $(DESTDIR)$(RULESDIR)/95-$(NAME).rules
	$(INSTALL) -Dm644 packaging/$(NAME).sysusers $(DESTDIR)$(SYSUSERSDIR)/$(NAME).conf
	$(INSTALL) -Dm644 packaging/$(NAME).modules $(DESTDIR)$(MODULESDIR)/$(NAME).conf

dist: $(SOURCES)
	mkdir -p dist
	rm -f dist/$(NAME)-*.tar.gz dist/$(NAME)-*.rpm dist/SHA256SUMS
	tar --owner=0 --group=0 --transform='s,^,$(ARCHIVE)/,' -czf dist/$(ARCHIVE).tar.gz $(SOURCES)

rpm: dist
	rm -rf build/rpmbuild/RPMS build/rpmbuild/SRPMS
	rpmbuild -ba --define '_topdir $(TOP)' --define '_sourcedir $(CURDIR)/dist' \
		--define '_buildhost localhost' $(NAME).spec
	cp $(TOP)/RPMS/*/$(ARCHIVE)-*.rpm $(TOP)/SRPMS/$(ARCHIVE)-*.src.rpm dist/
	cd dist && sha256sum $(ARCHIVE)-*.rpm $(ARCHIVE).tar.gz > SHA256SUMS

release:
	test "$$(git rev-parse HEAD)" = "$$(git rev-parse 'v$(VERSION)^{commit}')"
	test -z "$$(git status --porcelain)"
	$(MAKE) rpm

clean:
	rm -rf build dist
