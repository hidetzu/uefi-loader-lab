/* SPDX-License-Identifier: MIT */
/*
 * いちばん小さい「カーネル」。ELF で、1MiB に置かれる前提でリンクする。
 * ローダーが ExitBootServices を済ませてから、kmain を呼ぶ。
 * ここではもうファームウェアの ConOut は使えないので、到着した印を
 * シリアルポート（COM1、I/O ポート 0x3f8）に直接書いてから止まる。
 */
static inline void outb(unsigned short port, unsigned char v) {
  __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(port));
}

static inline unsigned char inb(unsigned short port) {
  unsigned char v;
  __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
  return v;
}

static void serial_puts(const char *s) {
  for (; *s; s++) {
    while ((inb(0x3f8 + 5) & 0x20) == 0)   /* 送信レジスターが空くのを待つ */
      ;
    outb(0x3f8, (unsigned char)*s);
  }
}

void kmain(void) {
  serial_puts("kernel.elf: reached kmain, halting\r\n");
  for (;;)
    __asm__ volatile("hlt");
}
