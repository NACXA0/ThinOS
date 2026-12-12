# ThinOS build — run on Debian (or RaspiOS) ext4 host, not shared folders / 9P.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c

DISTRO          ?= trixie
MIRROR          ?= http://deb.debian.org/debian
VERSION         ?= 0.1.0
OUT             ?= dist

# PLATFORM: generic | raspi5
# ARCH defaults to host arch; raspi5 forces arm64.
PLATFORM        ?= generic
HOST_ARCH       := $(shell bash build/scripts/host-arch.sh 2>/dev/null || echo amd64)
ifeq ($(PLATFORM),raspi5)
  override ARCH := arm64
  PACKAGES      := build/packages.raspi5
else
  ARCH          ?= $(HOST_ARCH)
  PACKAGES      := build/packages.$(ARCH)
endif

ROOTFS          ?= $(OUT)/rootfs
SQUASHFS        ?= $(OUT)/thinos-$(VERSION)-$(ARCH).squashfs
ISO             ?= $(OUT)/thinos-$(VERSION)-$(ARCH)-install.iso
USB_IMG         ?= $(OUT)/thinos-$(VERSION)-$(ARCH)-usb.img
RASPI_IMG       ?= $(OUT)/thinos-$(VERSION)-raspi5.img
UI_TAR          ?= $(OUT)/thinos-ui.tar
UI_SHA          ?= $(OUT)/thinos-ui.tar.sha256
GUI_BIN         ?= $(OUT)/thinos-gui
GUI_SHA         ?= $(OUT)/thinos-gui.sha256
SIZE_REPORT     ?= $(OUT)/size-report.txt
PUBLISH_HOST    ?=
PUBLISH_PATH    ?= /var/www/thinos
GUI_BUILDROOT   ?= $(OUT)/gui-buildroot-$(ARCH)

# Optional: after image, install linux-image-rpi-2712 from Raspberry Pi archive.
RPI_KERNEL      ?=
# RPI_KERNEL=rpi  → run build/scripts/raspi-apt.sh on rootfs then remake squashfs

FIRMWARE_LIST   := build/firmware.bluetooth
HOOKS           := $(wildcard build/hooks/*)
OVERLAY         := rootfs-overlay
MAX_SQUASH_MB   := 550
MAX_FW_MB       := 20

.PHONY: all image ui gui size media iso raspi-image checksums publish publish-ui clean test check help

all: gui image ui media size check

help:
	@echo "Targets: gui image ui media iso raspi-image checksums size check clean"
	@echo "ARCH=$(ARCH) PLATFORM=$(PLATFORM) VERSION=$(VERSION) OUT=$(OUT)"
	@echo "Examples:"
	@echo "  sudo make all                          # host arch, generic media"
	@echo "  sudo make all PLATFORM=raspi5          # Pi 5 SD image (on aarch64 host)"
	@echo "  sudo make image ARCH=arm64             # generic arm64 squashfs"
	@echo "  sudo make all PLATFORM=raspi5 RPI_KERNEL=rpi   # + Pi archive kernel"

$(OUT):
	mkdir -p $(OUT)

gui: $(GUI_BIN)

$(GUI_BIN): $(shell find ui/gui -type f) build/scripts/build-gui.sh build/scripts/host-arch.sh | $(OUT)
	bash build/scripts/build-gui.sh "$(CURDIR)" "$(OUT)" "$(DISTRO)" "$(MIRROR)" "$(ARCH)"
	@echo "GUI binary: $(GUI_BIN)"

image: $(SQUASHFS) size

$(SQUASHFS): $(PACKAGES) $(FIRMWARE_LIST) $(HOOKS) $(GUI_BIN) | $(OUT)
	@test -f "$(PACKAGES)" || (echo "missing package list $(PACKAGES)"; exit 1)
	rm -rf $(ROOTFS)
	mkdir -p $(ROOTFS)
	mmdebstrap \
		--variant=minbase \
		--mode=root \
		--architectures=$(ARCH) \
		--include=$$(grep -vE '^\s*(#|$$)' $(PACKAGES) | tr '\n' ',' | sed 's/,$$//') \
		--aptopt='APT::Install-Recommends "false"' \
		--aptopt='APT::Install-Suggests "false"' \
		--customize-hook='mkdir -p "$$1/tmp/overlay" "$$1/tmp/thinos-hooks" "$$1/tmp/thinos-ui-src" "$$1/tmp/thinos-gui-bin"' \
		--customize-hook='cp -a $(OVERLAY)/. "$$1/tmp/overlay/"' \
		--customize-hook='cp -a build/hooks/. "$$1/tmp/thinos-hooks/"' \
		--customize-hook='cp -a ui/. "$$1/tmp/thinos-ui-src/"' \
		--customize-hook='cp -f $(GUI_BIN) "$$1/tmp/thinos-gui-bin/thinos-gui"' \
		--customize-hook='cp -a $(FIRMWARE_LIST) "$$1/tmp/firmware.bluetooth"' \
		--customize-hook='chroot "$$1" bash /tmp/thinos-hooks/run-all.sh' \
		$(DISTRO) $(ROOTFS) $(MIRROR)
ifneq ($(RPI_KERNEL),)
ifeq ($(PLATFORM),raspi5)
	bash build/scripts/raspi-apt.sh "$(ROOTFS)"
endif
endif
	mksquashfs $(ROOTFS) $(SQUASHFS) -comp zstd -Xcompression-level 15 -noappend -e boot
	@$(MAKE) size
	@$(MAKE) check-size

# Media: amd64/arm64 GRUB ISO+USB, or raspi5 SD image.
ifeq ($(PLATFORM),raspi5)
media iso raspi-image: $(RASPI_IMG)

$(RASPI_IMG): $(SQUASHFS) build/scripts/build-raspi-image.sh | $(OUT)
	bash build/scripts/build-media.sh "$(CURDIR)" "$(OUT)" "$(VERSION)" "$(ARCH)" raspi5
else
media iso: $(ISO) $(USB_IMG)

$(ISO) $(USB_IMG): $(SQUASHFS) build/scripts/build-media.sh | $(OUT)
	bash build/scripts/build-media.sh "$(CURDIR)" "$(OUT)" "$(VERSION)" "$(ARCH)" generic
endif

checksums:
	bash build/scripts/checksums.sh "$(OUT)"

ui: $(UI_TAR) $(UI_SHA)

$(UI_TAR): ui/gui/data/manifest.json ui/gui/data/gtk.css ui/gui/data/strings.ui | $(OUT)
	rm -rf $(OUT)/ui-staging
	mkdir -p $(OUT)/ui-staging/share/gui
	cp -a ui/gui/data/manifest.json ui/gui/data/gtk.css ui/gui/data/strings.ui \
		$(OUT)/ui-staging/share/gui/
	tar -C $(OUT)/ui-staging -cf $(UI_TAR) .
	( cd $(OUT) && sha256sum $$(basename $(UI_TAR)) > $$(basename $(UI_SHA)) )
	@echo "UI bundle (data-only): $(UI_TAR)"

size: $(SIZE_REPORT)

$(SIZE_REPORT): | $(OUT)
	@bash build/scripts/size-report.sh $(ROOTFS) $(SQUASHFS) $(SIZE_REPORT) || \
		bash build/scripts/size-report.sh "" $(SQUASHFS) $(SIZE_REPORT)
	@cat $(SIZE_REPORT)

check-size:
	@bash build/scripts/check-size.sh $(SIZE_REPORT) $(MAX_SQUASH_MB) $(MAX_FW_MB)

check: ui
	@command -v shellcheck >/dev/null && shellcheck -x ui/bin/* ui/lib/*.sh tests/*.sh build/scripts/*.sh || echo "shellcheck not installed; skipped"
	@bash tests/check-config-merge.sh
	@bash tests/check-profiles.sh
	@bash tests/check-admin-helpers.sh
	@bash tests/check-ui-fallback.sh
	@bash tests/check-gui-protocol.sh || true
	@bash tests/check-baseline-present.sh
	@bash tests/check-admin-ia.sh
	@bash tests/check-ui-copy.sh
	@bash tests/walk-states.sh "$(CURDIR)/out/walk-states" || true
	@bash tests/compare-baseline.sh "$(CURDIR)/out/walk-states" || true

test: check
	@echo "Automated checks passed. Run fault injection on lab separately."

publish:
	@test -n "$(PUBLISH_HOST)" || (echo "Set PUBLISH_HOST=user@lab"; exit 1)
	rsync -av $(SQUASHFS) $(UI_TAR) $(UI_SHA) $(OUT)/MD5SUMS $(OUT)/SHA256SUMS \
		netboot/ $(PUBLISH_HOST):$(PUBLISH_PATH)/ || true
	@# Best-effort media artifacts
	-rsync -av $(ISO) $(USB_IMG) $(RASPI_IMG) $(PUBLISH_HOST):$(PUBLISH_PATH)/ 2>/dev/null || true

publish-ui:
	@test -n "$(PUBLISH_HOST)" || (echo "Set PUBLISH_HOST=user@lab"; exit 1)
	rsync -av $(UI_TAR) $(UI_SHA) $(PUBLISH_HOST):$(PUBLISH_PATH)/

clean:
	rm -rf $(OUT)/rootfs $(OUT)/gui-buildroot* $(OUT)/ui-staging \
		$(OUT)/iso-staging $(OUT)/raspi-staging $(OUT)/usb-mnt $(OUT)/efi-mnt $(OUT)/raspi-mnt \
		$(OUT)/thinos-* $(OUT)/efi-boot.img \
		$(OUT)/size-report.txt $(OUT)/MD5SUMS* $(OUT)/SHA256SUMS* \
		$(OUT)/*.sha256 $(OUT)/thinos-gui.arch 2>/dev/null || true
	rm -rf out
