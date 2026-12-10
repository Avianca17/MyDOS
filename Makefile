.DEFAULT_GOAL := all

BUILD_DIR := build
ISO_DIR := $(BUILD_DIR)/iso
KERNEL := $(ISO_DIR)/mydos/mydoskernel.bin
ISO_IMAGE := $(BUILD_DIR)/MyDOS.iso

CC := gcc
AS := nasm
LD := ld
XORRISO ?= xorriso
TAR ?= tar
DD ?= dd
QEMU ?= qemu-system-i386
QEMU_AUDIO_ARGS ?= -audiodev pa,id=pcspk -machine pc,pcspk-audiodev=pcspk
QEMU_BOOT_ARGS ?= -boot order=d,menu=off
DOOM_DISK ?= doom.img
DOOM_DISK_FORMAT ?= $(if $(filter %.qcow2,$(DOOM_DISK)),qcow2,raw)
DOOM_WAD ?= freedoom/freedoom1.wad
DOOM_DISK_SIZE ?= 134217728
comma := ,
QEMU_AHCI_ARGS = -device ahci,id=mydos-ahci -drive if=none,id=doomdisk,file=$(DOOM_DISK),format=$(DOOM_DISK_FORMAT) -device ide-hd,drive=doomdisk,bus=mydos-ahci.0
QEMU_STORAGE_ARGS ?= $(if $(wildcard $(DOOM_DISK)),$(QEMU_AHCI_ARGS),)
QEMU_NET_ARGS ?= -nic user,model=e1000
LIMINE ?= limine
LIMINE_DATA_DIR ?= $(shell $(LIMINE) --print-datadir)

CFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -Wall -Wextra -MMD -MP -mno-sse -mno-sse2 -mfpmath=387
CPPFLAGS := -I src -I src/kernel -I src/lib -I src/fs/fatfs/source -I src/programs/myeditor \
	-I src/lib/zstd -I src/lib/zstd/common -I src/lib/zstd/decompress \
	-include src/kernel/pkg/zstd_alloc.h

DOOM_DIR := src/programs/doom
DOOM_CPPFLAGS := -I $(DOOM_DIR)/port -I $(DOOM_DIR) -DNORMALUNIX -include alloca.h

LIMINE_BOOT_FILES := $(addprefix $(LIMINE_DATA_DIR)/, \
	limine-bios.sys limine-bios-cd.bin limine-uefi-cd.bin \
	BOOTX64.EFI BOOTIA32.EFI)

C_SOURCES := $(shell find src -type f -name '*.c' ! -path 'src/fs/littlefs/*' ! -path 'src/fs/fatfs/*' ! -path 'src/programs/user/*' ! -path 'src/programs/calc/*' ! -path 'src/programs/myeditor/*' | sort) \
     src/fs/fatfs/source/ff.c src/fs/fatfs/source/diskio.c src/fs/fatfs/source/ffunicode.c
ASM_SOURCES := $(shell find src -type f -name '*.asm' | sort)
LINKER_SCRIPT := linker.ld
USER_DIR := src/programs/user
USER_LD := user.ld
USER_CFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -Wall -Wextra -mno-sse -mno-sse2 -mfpmath=387
USER_SOURCES := $(shell find $(USER_DIR) -type f -name '*.c' | sort)
USER_BINARIES := $(patsubst $(USER_DIR)/%.c,$(BUILD_DIR)/bin/%.elf,$(USER_SOURCES))

C_OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
ASM_OBJECTS := $(patsubst src/%.asm,$(BUILD_DIR)/%.o,$(ASM_SOURCES))

-include $(C_OBJECTS:.o=.d)

.PHONY: all iso run limine-iso run-limine doom-disk user-binaries clean

all: $(ISO_IMAGE) user-binaries

iso: $(ISO_IMAGE)

limine-iso: $(ISO_IMAGE)

$(BUILD_DIR)/programs/doom/port/%.o: $(DOOM_DIR)/port/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(DOOM_CPPFLAGS) $(CFLAGS) -std=gnu11 -c $< -o $@

$(BUILD_DIR)/programs/doom/%.o: $(DOOM_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(DOOM_CPPFLAGS) $(CFLAGS) -std=gnu89 -w -c $< -o $@

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) -f elf32 $< -o $@

user-binaries: $(USER_BINARIES)

$(BUILD_DIR)/bin/%.elf: $(USER_DIR)/%.c $(USER_LD)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(USER_CFLAGS) -nostdlib -static -Wl,-T,$(USER_LD) $< -o $@

$(KERNEL): $(ASM_OBJECTS) $(C_OBJECTS) $(LINKER_SCRIPT)
	@mkdir -p $(dir $@)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) -o $@ $(ASM_OBJECTS) $(C_OBJECTS)

$(ISO_IMAGE): Makefile $(KERNEL) iso/limine.conf iso/limine-installed.conf image.png \
	src/kernel/drivers/Spleen-LICENSE.txt $(LIMINE_BOOT_FILES)
	@set -eu; \
	tmpdir=$$(mktemp -d "$(BUILD_DIR)/limine.XXXXXX"); \
	trap 'chmod -R u+w "$$tmpdir"; rm -rf "$$tmpdir"' EXIT; \
	root="$$tmpdir/iso"; package="$$tmpdir/package"; \
	mkdir -p "$$root/boot/limine" "$$root/EFI/BOOT" "$$root/mydos" \
		"$$root/usr/share/licenses/mydos" "$$package/boot/limine" \
		"$$package/EFI/BOOT" "$$package/usr/share/licenses/mydos"; \
	cp "$(KERNEL)" "$$root/mydos/mydoskernel.bin"; \
	cp src/kernel/drivers/Spleen-LICENSE.txt \
		"$$root/usr/share/licenses/mydos/Spleen-LICENSE.txt"; \
	cp image.png "$$root/boot/limine/background.png"; \
	cp iso/limine.conf "$$root/limine.conf"; \
	cp "$(LIMINE_DATA_DIR)/limine-bios.sys" "$$root/boot/limine/limine-bios.sys"; \
	cp "$(LIMINE_DATA_DIR)/limine-bios-cd.bin" "$$root/boot/limine/limine-bios-cd.bin"; \
	cp "$(LIMINE_DATA_DIR)/limine-uefi-cd.bin" "$$root/boot/limine/limine-uefi-cd.bin"; \
	cp "$(LIMINE_DATA_DIR)/BOOTX64.EFI" "$$root/EFI/BOOT/BOOTX64.EFI"; \
	cp "$(LIMINE_DATA_DIR)/BOOTIA32.EFI" "$$root/EFI/BOOT/BOOTIA32.EFI"; \
	$(XORRISO) -as mkisofs -R -r -J \
		-b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		-hfsplus -apm-block-size 2048 \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		-o "$$tmpdir/template.iso" "$$root"; \
	$(LIMINE) bios-install "$$tmpdir/template.iso"; \
	$(DD) if="$$tmpdir/template.iso" of="$$package/boot/limine/limine-bios-mbr.bin" \
		bs=512 count=1 status=none; \
	$(DD) if="$$tmpdir/template.iso" of="$$package/boot/limine/limine-bios-stage2.bin" \
		bs=512 skip=8 count=55 status=none; \
	mkdir -p "$$package/boot/limine" "$$package/EFI/BOOT"; \
	cp "$(KERNEL)" "$$package/boot/limine/mydoskernel.bin"; \
	cp src/kernel/drivers/Spleen-LICENSE.txt \
		"$$package/usr/share/licenses/mydos/Spleen-LICENSE.txt"; \
	cp image.png "$$package/boot/limine/background.png"; \
	cp iso/limine-installed.conf "$$package/limine.conf"; \
	cp iso/limine-installed.conf "$$package/boot/limine/limine.conf"; \
	cp "$(LIMINE_DATA_DIR)/limine-bios.sys" "$$package/boot/limine/limine-bios.sys"; \
	cp "$(LIMINE_DATA_DIR)/BOOTX64.EFI" "$$package/EFI/BOOT/BOOTX64.EFI"; \
	cp "$(LIMINE_DATA_DIR)/BOOTIA32.EFI" "$$package/EFI/BOOT/BOOTIA32.EFI"; \
	$(TAR) -cf "$$root/mydos/install.tar" -C "$$package" \
		usr/share/licenses/mydos/Spleen-LICENSE.txt limine.conf \
		boot/limine/limine.conf boot/limine/limine-bios.sys \
		boot/limine/limine-bios-mbr.bin boot/limine/limine-bios-stage2.bin \
		boot/limine/mydoskernel.bin boot/limine/background.png EFI/BOOT/BOOTX64.EFI EFI/BOOT/BOOTIA32.EFI; \
	$(XORRISO) -as mkisofs -R -r -J \
		-b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		-hfsplus -apm-block-size 2048 \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		-o "$@" "$$root"; \
	$(LIMINE) bios-install "$@"

doom-disk: user-binaries
	@set -eu; \
	if [ ! -f "$(DOOM_WAD)" ]; then \
		echo "Put a WAD at $(DOOM_WAD) or run: make doom-disk DOOM_WAD=path/to.wad"; \
		exit 1; \
	fi; \
	rm -f "$(DOOM_DISK)"; \
	truncate -s "$(DOOM_DISK_SIZE)" "$(DOOM_DISK)"; \
	mformat -i "$(DOOM_DISK)" -t 2048 -h 4 -n 32 -v MYDOS ::; \
	mmd -i "$(DOOM_DISK)" ::/BIN; \
	mcopy -i "$(DOOM_DISK)" "$(DOOM_WAD)" ::/; \
	mcopy -i "$(DOOM_DISK)" $(BUILD_DIR)/bin/app-misc/hello.elf ::/BIN/HELLO.ELF; \
	mcopy -i "$(DOOM_DISK)" $(BUILD_DIR)/bin/app-misc/matrix.elf ::/BIN/MATRIX.ELF; \
	mcopy -i "$(DOOM_DISK)" $(BUILD_DIR)/bin/app-misc/dosclock.elf ::/BIN/DOSCLOCK.ELF

run: $(ISO_IMAGE)
	$(QEMU) -cdrom $(ISO_IMAGE) $(QEMU_BOOT_ARGS) $(QEMU_AUDIO_ARGS) $(QEMU_STORAGE_ARGS) $(QEMU_NET_ARGS)

run-limine: run

clean:
	rm -rf $(BUILD_DIR)
