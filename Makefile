NAME := aero-brightness
VERSION := $(shell awk '/^Version:/ {print $$2}' $(NAME).spec)
ARCHIVE := $(NAME)-$(VERSION)
SOURCES := LICENSE README.md Makefile $(NAME).spec src/aero-brightness.c src/report.h \
           tests/report.c packaging/$(NAME)@.service packaging/95-$(NAME).rules
LIBEXECDIR ?= /usr/libexec
UNITDIR ?= /usr/lib/systemd/system
RULESDIR ?= /usr/lib/udev/rules.d
CFLAGS ?= -O2 -g -fstack-protector-strong
WARN := -Wall -Wextra -Wformat=2
TOP := $(CURDIR)/build/rpmbuild

.PHONY: all install check dist rpm clean
all: build/$(NAME)

build/$(NAME): src/aero-brightness.c src/report.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) $(LDFLAGS) -o $@ $<

build/test-report: tests/report.c src/report.h
	mkdir -p build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARN) $(LDFLAGS) -o $@ $<

check: all build/test-report
	./build/test-report

install: all
	install -Dm755 build/$(NAME) $(DESTDIR)$(LIBEXECDIR)/$(NAME)
	install -Dm644 packaging/$(NAME)@.service $(DESTDIR)$(UNITDIR)/$(NAME)@.service
	install -Dm644 packaging/95-$(NAME).rules $(DESTDIR)$(RULESDIR)/95-$(NAME).rules

dist: $(SOURCES)
	mkdir -p dist
	tar --owner=0 --group=0 --transform='s,^,$(ARCHIVE)/,' -czf dist/$(ARCHIVE).tar.gz $(SOURCES)

rpm: dist
	rpmbuild -ba --define '_topdir $(TOP)' --define '_sourcedir $(CURDIR)/dist' \
		--define '_buildhost localhost' $(NAME).spec
	cp $(TOP)/RPMS/*/$(ARCHIVE)-*.rpm $(TOP)/SRPMS/$(ARCHIVE)-*.src.rpm dist/
	cd dist && sha256sum $(ARCHIVE)-*.rpm $(ARCHIVE).tar.gz > SHA256SUMS

clean:
	rm -rf build dist
