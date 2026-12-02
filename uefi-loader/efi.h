/* SPDX-License-Identifier: MIT */
/*
 * uefi-loader が使う UEFI の型だけを、自分で書き起こしたもの。
 * 使わない関数のフィールドは void * で場所だけ取る。オフセットは下の _Static_assert で
 * 固定し、実際に呼んで動くことで確かめた。
 */
#ifndef UEFI_LOADER_EFI_H
#define UEFI_LOADER_EFI_H

#include <stdint.h>

typedef uint8_t    BOOLEAN;
typedef uint16_t   CHAR16;
typedef uint64_t   UINTN;
typedef UINTN      EFI_STATUS;
typedef void      *EFI_HANDLE;
typedef uint64_t   EFI_PHYSICAL_ADDRESS;

#define EFI_SUCCESS          ((EFI_STATUS)0)
#define EFI_ERROR_BIT        ((EFI_STATUS)1 << 63)
#define EFI_BUFFER_TOO_SMALL (EFI_ERROR_BIT | 5)
#define EFI_ERROR(s)         (((s) & EFI_ERROR_BIT) != 0)

typedef struct {
  uint32_t Data1;
  uint16_t Data2;
  uint16_t Data3;
  uint8_t  Data4[8];
} EFI_GUID;

typedef struct {
  uint64_t Signature;
  uint32_t Revision;
  uint32_t HeaderSize;
  uint32_t CRC32;
  uint32_t Reserved;
} EFI_TABLE_HEADER;

/* ---- 文字の出力 ---- */
typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
  void *Reset;
  EFI_STATUS (*OutputString)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, CHAR16 *String);
};

/* ---- Boot Services ---- */
enum { AllocateAnyPages = 0, AllocateMaxAddress = 1, AllocateAddress = 2 };
enum { EfiLoaderData = 2 };

typedef struct {
  EFI_TABLE_HEADER Hdr;
  void *RaiseTPL;
  void *RestoreTPL;
  EFI_STATUS (*AllocatePages)(uint32_t Type, uint32_t MemoryType, UINTN Pages,
                              EFI_PHYSICAL_ADDRESS *Memory);
  void *FreePages;
  EFI_STATUS (*GetMemoryMap)(UINTN *MapSize, void *Map, UINTN *MapKey,
                             UINTN *DescriptorSize, uint32_t *DescriptorVersion);
  EFI_STATUS (*AllocatePool)(uint32_t PoolType, UINTN Size, void **Buffer);
  void *FreePool;
  void *CreateEvent, *SetTimer, *WaitForEvent, *SignalEvent, *CloseEvent, *CheckEvent;
  void *InstallProtocolInterface, *ReinstallProtocolInterface, *UninstallProtocolInterface;
  EFI_STATUS (*HandleProtocol)(EFI_HANDLE Handle, EFI_GUID *Protocol, void **Interface);
  void *Reserved;
  void *RegisterProtocolNotify, *LocateHandle, *LocateDevicePath, *InstallConfigurationTable;
  EFI_STATUS (*LoadImage)(BOOLEAN BootPolicy, EFI_HANDLE ParentImageHandle,
                          void *DevicePath, void *SourceBuffer, UINTN SourceSize,
                          EFI_HANDLE *ImageHandle);
  EFI_STATUS (*StartImage)(EFI_HANDLE ImageHandle, UINTN *ExitDataSize, CHAR16 **ExitData);
  void *Exit;
  void *UnloadImage;
  EFI_STATUS (*ExitBootServices)(EFI_HANDLE ImageHandle, UINTN MapKey);
  /* この後のフィールドは使わないので書かない */
} EFI_BOOT_SERVICES;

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
  EFI_BOOT_SERVICES               *BootServices;
  UINTN                            NumberOfTableEntries;
  void                            *ConfigurationTable;
} EFI_SYSTEM_TABLE;

/* ---- 読み込まれたイメージの情報 ---- */
#define EFI_LOADED_IMAGE_PROTOCOL_GUID \
  { 0x5B1B31A1, 0x9562, 0x11d2, { 0x8E, 0x3F, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B } }

typedef struct {
  uint32_t          Revision;
  EFI_HANDLE        ParentHandle;
  EFI_SYSTEM_TABLE *SystemTable;
  EFI_HANDLE        DeviceHandle;     /* このイメージを読み込んだ元のデバイス */
  void             *FilePath;
  void             *Reserved;
  uint32_t          LoadOptionsSize;  /* LoadOptions のバイト数 */
  void             *LoadOptions;      /* イメージに渡す引数 */
  void             *ImageBase;
  uint64_t          ImageSize;
} EFI_LOADED_IMAGE_PROTOCOL;

/* ---- ファイル ---- */
#define EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID \
  { 0x964E5B22, 0x6459, 0x11d2, { 0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B } }

typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
struct EFI_FILE_PROTOCOL {
  uint64_t Revision;
  EFI_STATUS (*Open)(EFI_FILE_PROTOCOL *This, EFI_FILE_PROTOCOL **NewHandle,
                     CHAR16 *FileName, uint64_t OpenMode, uint64_t Attributes);
  EFI_STATUS (*Close)(EFI_FILE_PROTOCOL *This);
  void *Delete;
  EFI_STATUS (*Read)(EFI_FILE_PROTOCOL *This, UINTN *BufferSize, void *Buffer);
  void *Write;
  EFI_STATUS (*GetPosition)(EFI_FILE_PROTOCOL *This, uint64_t *Position);
  EFI_STATUS (*SetPosition)(EFI_FILE_PROTOCOL *This, uint64_t Position);
};
#define EFI_FILE_MODE_READ 1ULL

typedef struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;
struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
  uint64_t Revision;
  EFI_STATUS (*OpenVolume)(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *This, EFI_FILE_PROTOCOL **Root);
};

/* フィールドのオフセットを固定する */
#define OFF(t, f) __builtin_offsetof(t, f)
_Static_assert(OFF(EFI_SYSTEM_TABLE, ConOut) == 0x40, "ConOut");
_Static_assert(OFF(EFI_SYSTEM_TABLE, BootServices) == 0x60, "BootServices");
_Static_assert(OFF(EFI_BOOT_SERVICES, AllocatePages) == 0x28, "AllocatePages");
_Static_assert(OFF(EFI_BOOT_SERVICES, GetMemoryMap) == 0x38, "GetMemoryMap");
_Static_assert(OFF(EFI_BOOT_SERVICES, AllocatePool) == 0x40, "AllocatePool");
_Static_assert(OFF(EFI_BOOT_SERVICES, HandleProtocol) == 0x98, "HandleProtocol");
_Static_assert(OFF(EFI_BOOT_SERVICES, LoadImage) == 0xC8, "LoadImage");
_Static_assert(OFF(EFI_BOOT_SERVICES, StartImage) == 0xD0, "StartImage");
_Static_assert(OFF(EFI_BOOT_SERVICES, ExitBootServices) == 0xE8, "ExitBootServices");
_Static_assert(OFF(EFI_LOADED_IMAGE_PROTOCOL, DeviceHandle) == 0x18, "DeviceHandle");
_Static_assert(OFF(EFI_LOADED_IMAGE_PROTOCOL, LoadOptionsSize) == 0x30, "LoadOptionsSize");
_Static_assert(OFF(EFI_LOADED_IMAGE_PROTOCOL, LoadOptions) == 0x38, "LoadOptions");
_Static_assert(OFF(EFI_FILE_PROTOCOL, Read) == 0x20, "Read");
_Static_assert(OFF(EFI_FILE_PROTOCOL, SetPosition) == 0x38, "SetPosition");

#endif
