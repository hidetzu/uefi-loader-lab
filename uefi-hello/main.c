/* SPDX-License-Identifier: MIT */
#include "efi.h"

/* 表示する一文。読者はここを書き換えて再ビルドする */
#define MESSAGE L"uefi-hello: this line was printed by my efi_main\r\n"

/*
 * ファームウェアが \EFI\BOOT\BOOTX64.EFI を読み込み、この関数を呼ぶ。
 * image は自分を表すハンドル、st はファームウェアが用意したシステムテーブル。
 */
EFI_STATUS efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st) {
  (void)image;

  /* 今度は自分の側から、ファームウェアの出力サービスを呼ぶ */
  EFI_STATUS s = st->ConOut->OutputString(st->ConOut, MESSAGE);

  /*
   * 戻らずに止まる。戻るとファームウェアが次のブートオプション（ブートメニュー）に
   * 進み、画面の一文が上書きされて観察しにくくなるため。
   */
  for (;;)
    __asm__ volatile("hlt");
  return s;
}
