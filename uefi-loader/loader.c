/* SPDX-License-Identifier: MIT */
/*
 * uefi-loader：ESP から次の段を読み込んで渡す、小さな UEFI のブートローダー。
 *
 *   \kernel.elf   があれば … ELF を読んで PT_LOAD を置き、ExitBootServices の後にエントリーポイントを呼ぶ
 *   \vmlinuz.efi  があれば … PE のイメージとして LoadImage / StartImage で起動する
 *                             （Linux の EFI スタブ。引数は LINUX_CMDLINE）
 */
#include "efi.h"
#include "elf64.h"

#ifndef LINUX_CMDLINE
#define LINUX_CMDLINE L"console=ttyS0 initrd=\\initramfs.img"
#endif

static EFI_SYSTEM_TABLE  *g_st;
static EFI_BOOT_SERVICES *g_bs;

static void puts16(CHAR16 *s) { g_st->ConOut->OutputString(g_st->ConOut, s); }

static void puthex(uint64_t v) {
  CHAR16 buf[19] = L"0x";
  int n = 2, started = 0;
  for (int shift = 60; shift >= 0; shift -= 4) {
    unsigned d = (v >> shift) & 0xf;
    if (d || started || shift == 0) {
      buf[n++] = (CHAR16)(d < 10 ? L'0' + d : L'a' + d - 10);
      started = 1;
    }
  }
  buf[n] = 0;
  puts16(buf);
}

static void halt(void) {
  for (;;)
    __asm__ volatile("hlt");
}

static void fail(CHAR16 *what, EFI_STATUS s) {
  puts16(L"loader: FAIL ");
  puts16(what);
  puts16(L" status ");
  puthex(s);
  puts16(L"\r\n");
  halt();
}

static void copy(void *dst, const void *src, uint64_t n) {
  uint8_t *d = dst;
  const uint8_t *s = src;
  while (n--) *d++ = *s++;
}

static void zero(void *dst, uint64_t n) {
  uint8_t *d = dst;
  while (n--) *d++ = 0;
}

/* root から name を丸ごと読む。なければ 0 を返す */
static void *read_file(EFI_FILE_PROTOCOL *root, CHAR16 *name, UINTN *size) {
  EFI_FILE_PROTOCOL *f;
  if (EFI_ERROR(root->Open(root, &f, name, EFI_FILE_MODE_READ, 0)))
    return 0;

  /* サイズ：末尾へ動かして、そこの位置を読む */
  uint64_t end = 0;
  EFI_STATUS s = f->SetPosition(f, 0xFFFFFFFFFFFFFFFFULL);
  if (!EFI_ERROR(s)) s = f->GetPosition(f, &end);
  if (!EFI_ERROR(s)) s = f->SetPosition(f, 0);
  if (EFI_ERROR(s)) fail(L"file size", s);

  void *buf;
  s = g_bs->AllocatePool(EfiLoaderData, end, &buf);
  if (EFI_ERROR(s)) fail(L"AllocatePool", s);

  UINTN n = end;
  s = f->Read(f, &n, buf);
  if (EFI_ERROR(s) || n != end) fail(L"Read", s);
  f->Close(f);

  *size = n;
  return buf;
}

/* ---- 道 1：ELF のカーネル ---- */
static void boot_elf(EFI_HANDLE image, uint8_t *buf, UINTN size) {
  Elf64_Ehdr *eh = (Elf64_Ehdr *)buf;
  if (size < sizeof(*eh) || eh->e_ident[0] != 0x7f || eh->e_ident[1] != 'E' ||
      eh->e_ident[2] != 'L' || eh->e_ident[3] != 'F' || eh->e_ident[4] != 2 ||
      eh->e_type != ET_EXEC || eh->e_machine != EM_X86_64)
    fail(L"not an x86-64 ET_EXEC ELF", 0);

#ifdef SHIFT   /* 観察用：リンカーが前提にした 0x100000 ではなく、ファームウェア任せのアドレスに置く */
  {
    EFI_PHYSICAL_ADDRESS nb = 0;
    EFI_STATUS s = g_bs->AllocatePages(AllocateAnyPages, EfiLoaderData, 2, &nb);
    if (EFI_ERROR(s)) fail(L"AllocatePages", s);
    for (int i = 0; i < eh->e_phnum; i++) {
      Elf64_Phdr *ph = (Elf64_Phdr *)(buf + eh->e_phoff + (uint64_t)i * eh->e_phentsize);
      if (ph->p_type != PT_LOAD || ph->p_memsz == 0) continue;
      copy((void *)(nb + ph->p_paddr - 0x100000), buf + ph->p_offset, ph->p_filesz);
    }
    puts16(L"loader: placed at "); puthex(nb);
    puts16(L" instead of 0x100000, entry "); puthex(nb + eh->e_entry - 0x100000);
    puts16(L"\r\n");
    void (__attribute__((sysv_abi)) *e)(void) =
        (void (__attribute__((sysv_abi)) *)(void))(nb + eh->e_entry - 0x100000);
    e();
    halt();
  }
#endif
  for (int i = 0; i < eh->e_phnum; i++) {
    Elf64_Phdr *ph = (Elf64_Phdr *)(buf + eh->e_phoff + (uint64_t)i * eh->e_phentsize);
    if (ph->p_type != PT_LOAD || ph->p_memsz == 0) continue;

    /* p_paddr を含むページを、アドレスを指定してファームウェアから確保する */
    EFI_PHYSICAL_ADDRESS base = ph->p_paddr & ~0xfffULL;
    UINTN pages = (ph->p_paddr + ph->p_memsz - base + 0xfff) >> 12;
    EFI_STATUS s = g_bs->AllocatePages(AllocateAddress, EfiLoaderData, pages, &base);
    if (EFI_ERROR(s)) fail(L"AllocatePages", s);

    copy((void *)ph->p_paddr, buf + ph->p_offset, ph->p_filesz);
    zero((void *)(ph->p_paddr + ph->p_filesz), ph->p_memsz - ph->p_filesz);

    puts16(L"loader: PT_LOAD paddr "); puthex(ph->p_paddr);
    puts16(L" filesz ");               puthex(ph->p_filesz);
    puts16(L" memsz ");                puthex(ph->p_memsz);
    puts16(L"\r\n");
  }

  puts16(L"loader: entry "); puthex(eh->e_entry);
  puts16(L", calling ExitBootServices\r\n");

  /*
   * メモリマップを取り、そのマップキー（MapKey）を ExitBootServices に渡す。
   * メモリマップを取った後に Boot Services を呼ぶとマップキーが古くなるので、ここから先は
   * ConOut にも出さない。マップキーが古いと言われたら、取り直してもう一度だけ試す。
   */
#ifdef NO_EXIT   /* 観察用：ExitBootServices を呼ばずにエントリーポイントを呼ぶ */
  {
    void (__attribute__((sysv_abi)) *e)(void) =
        (void (__attribute__((sysv_abi)) *)(void))eh->e_entry;
    e();
    halt();
  }
#endif
  static uint8_t map[32 * 1024];
  for (int attempt = 0; attempt < 2; attempt++) {
    UINTN map_size = sizeof(map), key, desc_size;
    uint32_t desc_ver;
    EFI_STATUS s = g_bs->GetMemoryMap(&map_size, map, &key, &desc_size, &desc_ver);
    if (EFI_ERROR(s)) fail(L"GetMemoryMap", s);
#ifdef STALE_KEY   /* 観察用：1回目だけ、メモリマップを取った後にメモリを確保する */
    if (attempt == 0) {
      EFI_PHYSICAL_ADDRESS extra = 0;
      g_bs->AllocatePages(AllocateAnyPages, EfiLoaderData, 1, &extra);
    }
#endif
    EFI_STATUS es = g_bs->ExitBootServices(image, key);
#ifdef STALE_KEY
    if (EFI_ERROR(es)) {
      puts16(L"loader: ExitBootServices failed status "); puthex(es);
      puts16(L", retrying\r\n");
    }
#endif
    if (!EFI_ERROR(es)) {
      /* ここからファームウェアの Boot Services は使えない。カーネルは System V の規約 */
#ifdef NO_SYSV
      void (*entry)(void) = (void (*)(void))eh->e_entry;
#else
      void (__attribute__((sysv_abi)) *entry)(void) =
          (void (__attribute__((sysv_abi)) *)(void))eh->e_entry;
#endif
      entry();
      halt();
    }
  }
  fail(L"ExitBootServices", 0);
}

/* ---- 道 2：PE のイメージ（Linux の EFI スタブ）---- */
static void boot_pe(EFI_HANDLE image, EFI_HANDLE device, void *buf, UINTN size) {
  EFI_HANDLE child;
  EFI_STATUS s = g_bs->LoadImage(0, image, 0, buf, size, &child);
  if (EFI_ERROR(s)) fail(L"LoadImage", s);

  EFI_GUID li_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
  EFI_LOADED_IMAGE_PROTOCOL *li;
  s = g_bs->HandleProtocol(child, &li_guid, (void **)&li);
  if (EFI_ERROR(s)) fail(L"HandleProtocol(child)", s);

  /* カーネルの引数を渡す */
  static CHAR16 cmdline[] = LINUX_CMDLINE;
  li->LoadOptions = cmdline;
  li->LoadOptionsSize = sizeof(cmdline);

  /*
   * メモリから読み込ませたので、子のイメージは「どのデバイスから来たか」を
   * 持っていない。initrd= のファイルを探せるように、自分のデバイスを教える。
   */
#ifndef NO_DEVICE_HANDLE   /* 観察用：定義すると、デバイスを教えない */
  if (li->DeviceHandle == 0) li->DeviceHandle = device;
#else
  (void)device;
#endif

  puts16(L"loader: child DeviceHandle "); puthex((uint64_t)li->DeviceHandle); puts16(L"\r\n");
  puts16(L"loader: image base "); puthex((uint64_t)li->ImageBase);
  puts16(L" size ");              puthex(li->ImageSize);
  puts16(L", calling StartImage\r\n");

  s = g_bs->StartImage(child, 0, 0);
  fail(L"StartImage returned", s);
}

EFI_STATUS efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st) {
  g_st = st;
  g_bs = st->BootServices;
  puts16(L"loader: uefi-loader started\r\n");

  /* 自分が読み込まれたデバイス → そのファイルシステム → ルートディレクトリ */
  EFI_GUID li_guid = EFI_LOADED_IMAGE_PROTOCOL_GUID;
  EFI_GUID fs_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
  EFI_LOADED_IMAGE_PROTOCOL *li;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
  EFI_FILE_PROTOCOL *root;

  EFI_STATUS s = g_bs->HandleProtocol(image, &li_guid, (void **)&li);
  if (EFI_ERROR(s)) fail(L"HandleProtocol(LoadedImage)", s);
#ifdef SHOW_BASE   /* 観察用：ファームウェアが自分を置いたアドレス */
  puts16(L"loader: my image base "); puthex((uint64_t)li->ImageBase);
  puts16(L" size "); puthex(li->ImageSize); puts16(L"\r\n");
#endif
  s = g_bs->HandleProtocol(li->DeviceHandle, &fs_guid, (void **)&fs);
  if (EFI_ERROR(s)) fail(L"HandleProtocol(SimpleFileSystem)", s);
  s = fs->OpenVolume(fs, &root);
  if (EFI_ERROR(s)) fail(L"OpenVolume", s);

  UINTN size;
  void *buf = read_file(root, L"\\kernel.elf", &size);
  if (buf) {
    puts16(L"loader: read \\kernel.elf size "); puthex(size); puts16(L"\r\n");
    boot_elf(image, buf, size);
  }
  buf = read_file(root, L"\\vmlinuz.efi", &size);
  if (buf) {
    puts16(L"loader: read \\vmlinuz.efi size "); puthex(size); puts16(L"\r\n");
    boot_pe(image, li->DeviceHandle, buf, size);
  }
  fail(L"no \\kernel.elf or \\vmlinuz.efi", 0);
  return EFI_SUCCESS;
}
