/* SPDX-License-Identifier: MIT */
/*
 * uefi-hello が使う UEFI の型だけを、自分で書き起こしたもの。
 * 並びは UEFI 仕様の System Table と Simple Text Output Protocol に合わせた。
 * 使わない関数のフィールドは void * で場所だけ取る（中身を呼ばないので型は要らない）。
 */
#ifndef UEFI_HELLO_EFI_H
#define UEFI_HELLO_EFI_H

#include <stdint.h>

typedef uint16_t   CHAR16;   /* UCS-2 の1文字 */
typedef uint64_t   UINTN;    /* x64 ではポインタと同じ 64 ビット */
typedef UINTN      EFI_STATUS;
typedef void      *EFI_HANDLE;

#define EFI_SUCCESS ((EFI_STATUS)0)

typedef struct {
  uint64_t Signature;
  uint32_t Revision;
  uint32_t HeaderSize;
  uint32_t CRC32;
  uint32_t Reserved;
} EFI_TABLE_HEADER;

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* 文字列を出す関数の型。String は 0 で終わる UCS-2 */
typedef EFI_STATUS (*EFI_TEXT_STRING)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
                                      CHAR16 *String);

struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
  void           *Reset;
  EFI_TEXT_STRING OutputString;
  /* この後のフィールド（TestString など）は使わないので書かない */
};

typedef struct {
  EFI_TABLE_HEADER                 Hdr;
  CHAR16                          *FirmwareVendor;
  uint32_t                         FirmwareRevision;
  EFI_HANDLE                       ConsoleInHandle;
  void                            *ConIn;
  EFI_HANDLE                       ConsoleOutHandle;
  EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
  EFI_HANDLE                       StandardErrorHandle;
  EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;
  void                            *RuntimeServices;
  void                            *BootServices;
  UINTN                            NumberOfTableEntries;
  void                            *ConfigurationTable;
} EFI_SYSTEM_TABLE;

/* フィールドのオフセットを、逆アセンブルで観測した値と照合できるように固定しておく */
_Static_assert(sizeof(EFI_TABLE_HEADER) == 24, "EFI_TABLE_HEADER size");
_Static_assert(__builtin_offsetof(EFI_SYSTEM_TABLE, ConOut) == 0x40, "ConOut offset");
_Static_assert(__builtin_offsetof(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL, OutputString) == 0x08,
               "OutputString offset");

#endif
