# SPDX-License-Identifier: MIT
# 実行場所はすべて Arch ホスト。
#   make            build/esp/EFI/BOOT/BOOTX64.EFI を作る
#   make run        QEMU を起動（画面はウィンドウ、シリアルはこの端末）
#   make clean      build/ を消す
CC     := clang
LD     := lld-link
OVMF   := /usr/share/edk2/x64
BUILD  := build
EFI    := $(BUILD)/esp/EFI/BOOT/BOOTX64.EFI

# x86_64-unknown-windows: PE/COFF 形式と Microsoft x64 の呼び出し規約で出力する
# -fshort-wchar: L"..." を 2 バイト文字（CHAR16）にする
# -ffreestanding / -fno-stack-protector: 標準ライブラリもスタック保護の実行時関数もない
# -mno-red-zone: ファームウェアの割り込みでスタック下の領域を壊されないようにする
CFLAGS := --target=x86_64-unknown-windows -ffreestanding -fshort-wchar \
          -mno-red-zone -fno-stack-protector -Wall -Wextra -O2
# /Brepro: PE ヘッダに作成時刻を入れず、同じソースから同じバイナリを作る
LDFLAGS := /subsystem:efi_application /entry:efi_main /nodefaultlib /Brepro

QEMU_FW := -drive if=pflash,format=raw,readonly=on,file=$(OVMF)/OVMF_CODE.4m.fd \
           -drive if=pflash,format=raw,file=$(BUILD)/OVMF_VARS.4m.fd
QEMU    := qemu-system-x86_64 -machine q35 -m 256M $(QEMU_FW) \
           -drive format=raw,file=fat:rw:$(BUILD)/esp

all: $(EFI)

$(BUILD)/main.o: main.c efi.h
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(EFI): $(BUILD)/main.o
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) /out:$@ $<

# OVMF_VARS（UEFI 変数の保存先）は QEMU が書き込むので、コピーを渡す
$(BUILD)/OVMF_VARS.4m.fd:
	@mkdir -p $(BUILD)
	cp $(OVMF)/OVMF_VARS.4m.fd $@

run: $(EFI) $(BUILD)/OVMF_VARS.4m.fd
	$(QEMU) -serial stdio

clean:
	rm -rf $(BUILD)

.PHONY: all run clean
