/* SPDX-License-Identifier: MIT */
/* ELF64 のうち、ローダーが読むフィールドだけ（System V gABI 第4章「ELF Header」、第5章「Program Header」） */
#ifndef UEFI_LOADER_ELF64_H
#define UEFI_LOADER_ELF64_H

#include <stdint.h>

typedef struct {
  uint8_t  e_ident[16];   /* 先頭 4 バイトが 0x7f 'E' 'L' 'F'。[4] が 2 なら 64 ビット */
  uint16_t e_type;        /* 2 = ET_EXEC */
  uint16_t e_machine;     /* 62 = EM_X86_64 */
  uint32_t e_version;
  uint64_t e_entry;       /* エントリーポイント */
  uint64_t e_phoff;       /* プログラムヘッダーテーブルの位置 */
  uint64_t e_shoff;
  uint32_t e_flags;
  uint16_t e_ehsize;
  uint16_t e_phentsize;   /* プログラムヘッダー 1 個のサイズ */
  uint16_t e_phnum;       /* プログラムヘッダーの数 */
  uint16_t e_shentsize;
  uint16_t e_shnum;
  uint16_t e_shstrndx;
} Elf64_Ehdr;

typedef struct {
  uint32_t p_type;        /* 1 = PT_LOAD */
  uint32_t p_flags;
  uint64_t p_offset;      /* ファイルの中の位置 */
  uint64_t p_vaddr;
  uint64_t p_paddr;       /* 置くアドレス */
  uint64_t p_filesz;      /* ファイルにあるサイズ */
  uint64_t p_memsz;       /* メモリで占めるサイズ（filesz より大きい分は 0 で埋める） */
  uint64_t p_align;
} Elf64_Phdr;

#define ET_EXEC   2
#define EM_X86_64 62
#define PT_LOAD   1

_Static_assert(sizeof(Elf64_Ehdr) == 64, "Elf64_Ehdr");
_Static_assert(sizeof(Elf64_Phdr) == 56, "Elf64_Phdr");

#endif
