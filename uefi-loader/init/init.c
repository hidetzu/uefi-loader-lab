/* SPDX-License-Identifier: MIT */
/*
 * Linux が最初に動かすプログラム（initramfs の /init）。libc を使わず、
 * システムコールを直接呼ぶ。一文を出して、電源を切る。
 */
static long sys3(long n, long a, long b, long c) {
  long r;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c)
                   : "rcx", "r11", "memory");
  return r;
}

static long sys4(long n, long a, long b, long c, long d) {
  long r;
  register long r10 __asm__("r10") = d;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10)
                   : "rcx", "r11", "memory");
  return r;
}

void _start(void) {
  static const char msg[] = "init: hello from /init, started by Linux booted via uefi-loader\n";
  sys3(1, 1, (long)msg, sizeof(msg) - 1);                 /* write(1, msg, len) */
  /* reboot(MAGIC1, MAGIC2, POWER_OFF)。値は reboot(2) のマニュアルにある */
  sys4(169, 0xfee1dead, 672274793, 0x4321fedc, 0);
  for (;;)
    ;
}
