VERSION  := 0.0.2
CC       ?= gcc
SCANNER  ?= wayland-scanner
PKG_DEPS := wayland-client cairo pangocairo xkbcommon

PREFIX      ?= /usr/local
BINDIR      ?= $(PREFIX)/bin
DESTDIR     ?=
USER_BINDIR ?= $(HOME)/.local/bin

WL_PROTO_DIR := $(shell pkg-config --variable=pkgdatadir wayland-protocols 2>/dev/null || echo /usr/share/wayland-protocols)
XDG_SHELL_XML   := $(WL_PROTO_DIR)/stable/xdg-shell/xdg-shell.xml
LAYER_SHELL_XML := protocols/wlr-layer-shell-unstable-v1.xml

CFLAGS_BASE := -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Werror -Wno-unused-parameter
ifeq ($(PORTABLE),1)
  CFLAGS_OPT := -O3 -mtune=generic -flto -fomit-frame-pointer -ffunction-sections -fdata-sections
else
  CFLAGS_OPT := -O3 -march=native -flto -fomit-frame-pointer -ffunction-sections -fdata-sections
endif

PKG_CFLAGS  := $(shell pkg-config --cflags $(PKG_DEPS))
PKG_LIBS    := $(shell pkg-config --libs $(PKG_DEPS)) -lm

BUILD_DIR   := build
GEN_DIR     := $(BUILD_DIR)/gen
DIST_DIR    := dist
TARGET      := $(BUILD_DIR)/bsod-surprise
ARCH        := $(shell uname -m)
PKG_NAME    := bsod-surprise-$(VERSION)-linux-$(ARCH)

GEN_HDRS := $(GEN_DIR)/xdg-shell-client-protocol.h \
            $(GEN_DIR)/wlr-layer-shell-unstable-v1-client-protocol.h
GEN_SRCS := $(GEN_DIR)/xdg-shell-client-protocol.c \
            $(GEN_DIR)/wlr-layer-shell-unstable-v1-client-protocol.c

.PHONY: all check-deps install user-install uninstall package analyze clean

all: $(TARGET)

check-deps:
	@command -v $(CC) >/dev/null 2>&1 || { echo "Missing C compiler: $(CC)"; exit 1; }
	@command -v $(SCANNER) >/dev/null 2>&1 || { echo "Missing wayland-scanner"; exit 1; }
	@command -v pkg-config >/dev/null 2>&1 || { echo "Missing pkg-config"; exit 1; }
	@pkg-config --exists $(PKG_DEPS) || { echo "Missing development libraries: $(PKG_DEPS)"; exit 1; }
	@test -f "$(XDG_SHELL_XML)" || { echo "Missing wayland-protocols ($(XDG_SHELL_XML))"; exit 1; }
	@echo "All build dependencies satisfied."

$(GEN_DIR):
	@mkdir -p $(GEN_DIR)

$(GEN_DIR)/xdg-shell-client-protocol.h: $(XDG_SHELL_XML) | $(GEN_DIR)
	$(SCANNER) client-header $< $@

$(GEN_DIR)/xdg-shell-client-protocol.c: $(XDG_SHELL_XML) | $(GEN_DIR)
	$(SCANNER) private-code $< $@

$(GEN_DIR)/wlr-layer-shell-unstable-v1-client-protocol.h: $(LAYER_SHELL_XML) | $(GEN_DIR)
	$(SCANNER) client-header $< $@

$(GEN_DIR)/wlr-layer-shell-unstable-v1-client-protocol.c: $(LAYER_SHELL_XML) | $(GEN_DIR)
	$(SCANNER) private-code $< $@

$(TARGET): src/main.c $(GEN_HDRS) $(GEN_SRCS)
	$(CC) $(CFLAGS_BASE) $(CFLAGS_OPT) $(CFLAGS) -I$(GEN_DIR) $(PKG_CFLAGS) \
		src/main.c $(GEN_SRCS) \
		-Wl,--gc-sections -flto $(LDFLAGS) $(PKG_LIBS) -o $@
	strip --strip-all $@

analyze: $(GEN_HDRS)
	$(CC) -std=c11 -D_GNU_SOURCE -Wall -Wextra -Wpedantic -Wno-unused-parameter \
		-O2 -fanalyzer -I$(GEN_DIR) $(PKG_CFLAGS) -c src/main.c -o /dev/null

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/bsod-surprise
	install -Dm644 LICENSE $(DESTDIR)$(PREFIX)/share/licenses/bsod-surprise/LICENSE

user-install: $(TARGET)
	install -Dm755 $(TARGET) $(USER_BINDIR)/bsod-surprise

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/bsod-surprise
	rm -rf $(DESTDIR)$(PREFIX)/share/licenses/bsod-surprise

package:
	$(MAKE) clean
	$(MAKE) PORTABLE=1 all
	@mkdir -p $(DIST_DIR)/$(PKG_NAME)/examples
	install -Dm755 $(TARGET) $(DIST_DIR)/$(PKG_NAME)/bsod-surprise
	install -Dm644 README.md $(DIST_DIR)/$(PKG_NAME)/README.md
	install -Dm644 LICENSE $(DIST_DIR)/$(PKG_NAME)/LICENSE
	install -Dm755 scripts/install.sh $(DIST_DIR)/$(PKG_NAME)/install.sh
	cp -r examples/. $(DIST_DIR)/$(PKG_NAME)/examples/
	tar -C $(DIST_DIR) -czf $(DIST_DIR)/$(PKG_NAME).tar.gz $(PKG_NAME)
	sha256sum $(DIST_DIR)/$(PKG_NAME).tar.gz > $(DIST_DIR)/$(PKG_NAME).tar.gz.sha256
	rm -rf $(DIST_DIR)/$(PKG_NAME)
	@ls -lh $(DIST_DIR)/$(PKG_NAME).tar.gz $(DIST_DIR)/$(PKG_NAME).tar.gz.sha256

clean:
	rm -rf $(BUILD_DIR) $(DIST_DIR)
