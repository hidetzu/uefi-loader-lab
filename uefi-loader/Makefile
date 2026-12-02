# SPDX-License-Identifier: MIT
# 実行場所はすべて Arch ホスト。
#   make             ローダー（BOOTX64.EFI）と kernel.elf を作る
#   make run-elf     ローダー → kernel.elf（シリアルに一文を出して止まる）
#   make run-linux   ローダー → Linux（VMLINUZ= で指定。既定は /boot/vmlinuz-linux）
#   make clean       build/ を消す
# 観察用の切り替えは EXTRA_CFLAGS=-D名前 で渡す（README.md の表）
CC     := clang
OVMF   := /usr/share/edk2/x64
BUILD  := build
VMLINUZ ?= /boot/vmlinuz-linux
MEM     ?= 1G

# ローダー：PE/COFF と Microsoft x64 の呼び出し規約（uefi-hello と同じ）
EFI_CFLAGS  := --target=x86_64-unknown-windows -ffreestanding -fshort-wchar \
               -mno-red-zone -fno-stack-protector -Wall -Wextra -O2
EFI_LDFLAGS := /subsystem:efi_application /entry:efi_main /nodefaultlib /Brepro

# カーネル：ELF と System V の呼び出し規約。1MiB に置く前提でリンクする
# K_PIC=-fpie にすると、どこに置かれても動く機械語になる（本の観察用）
K_PIC     ?= -fno-pic
K_CFLAGS  := --target=x86_64-unknown-none-elf -ffreestanding $(K_PIC) -mno-red-zone \
             -mno-sse -fno-stack-protector -Wall -Wextra -O2
K_LDFLAGS := -static -e kmain --image-base=0x100000 -z max-page-size=0x1000

ESP_ELF   := $(BUILD)/esp-elf
ESP_LINUX := $(BUILD)/esp-linux
LOADER    := $(BUILD)/BOOTX64.EFI
KERNEL    := $(BUILD)/kernel.elf
INITRD    := $(BUILD)/initramfs.img

QEMU = qemu-system-x86_64 -machine q35 -m $(MEM) -display none -monitor none -no-reboot \
       -drive if=pflash,format=raw,readonly=on,file=$(OVMF)/OVMF_CODE.4m.fd \
       -drive if=pflash,format=raw,file=$(BUILD)/OVMF_VARS.4m.fd -serial stdio

all: $(LOADER) $(KERNEL)

$(BUILD)/loader.o: loader.c efi.h elf64.h
	@mkdir -p $(BUILD)
	$(CC) $(EFI_CFLAGS) $(EXTRA_CFLAGS) -c $< -o $@

$(LOADER): $(BUILD)/loader.o
	lld-link $(EFI_LDFLAGS) /out:$@ $<

$(BUILD)/kernel.o: kernel/kernel.c
	@mkdir -p $(BUILD)
	$(CC) $(K_CFLAGS) -c $< -o $@

$(KERNEL): $(BUILD)/kernel.o
	ld.lld $(K_LDFLAGS) -o $@ $<

# Linux に渡す最小の initramfs：/init だけ（libc を使わない静的なプログラム）
$(BUILD)/init: init/init.c
	@mkdir -p $(BUILD)
	$(CC) --target=x86_64-unknown-linux-gnu -static -nostdlib -ffreestanding \
	      -fno-stack-protector -O2 -Wall -Wextra -fuse-ld=lld -Wl,-e,_start $< -o $@

$(INITRD): $(BUILD)/init
	@mkdir -p $(BUILD)/initramfs
	cp $(BUILD)/init $(BUILD)/initramfs/init
	cd $(BUILD)/initramfs && echo init | bsdcpio -o -H newc --quiet > ../initramfs.img

# OVMF_VARS は QEMU が書き込むので、コピーを渡す
$(BUILD)/OVMF_VARS.4m.fd:
	@mkdir -p $(BUILD)
	cp $(OVMF)/OVMF_VARS.4m.fd $@

run-elf: all $(BUILD)/OVMF_VARS.4m.fd
	@mkdir -p $(ESP_ELF)/EFI/BOOT
	cp $(LOADER) $(ESP_ELF)/EFI/BOOT/BOOTX64.EFI
	cp $(KERNEL) $(ESP_ELF)/kernel.elf
	$(QEMU) -drive format=raw,file=fat:rw:$(ESP_ELF)

run-linux: $(LOADER) $(INITRD) $(BUILD)/OVMF_VARS.4m.fd
	@mkdir -p $(ESP_LINUX)/EFI/BOOT
	cp $(LOADER) $(ESP_LINUX)/EFI/BOOT/BOOTX64.EFI
	cp $(VMLINUZ) $(ESP_LINUX)/vmlinuz.efi
	cp $(INITRD) $(ESP_LINUX)/initramfs.img
	$(QEMU) -drive format=raw,file=fat:rw:$(ESP_LINUX)

clean:
	rm -rf $(BUILD)

.PHONY: all run-elf run-linux clean
