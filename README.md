# QEMUで動かす小さなUEFIローダー

QEMUとOVMFの上で、UEFIアプリケーションを1つ動かし、それをELFのカーネルを起動するローダーに育てるまでのサンプルコードです。Zenn Bookの追実験用コードを兼ねています。

- コードはすべて自作です。EDK IIやgnu-efiは使っていません
- ログに出るアドレスやサイズは、環境（QEMU、OVMF、コンパイラーの版）で変わることがあります

## 動作環境

Arch Linuxで動かして確かめました（2026-12-03）。

| 項目 | 内容 |
|---|---|
| 実行環境 | x86_64のQEMU（マシンは `q35`）とOVMF |
| QEMU | `qemu-system-x86 11.1.3-1` |
| OVMF | `edk2-ovmf 202608-1`（`/usr/share/edk2/x64/`） |
| コンパイラーとリンカー | `clang 23.1.5-1`、`lld 23.1.5-1` |

ほかのディストリビューションでは、OVMFのファイルの場所が違います。各 `Makefile` の `OVMF` を書き換えてください。

## 構成

| ディレクトリ | 内容 | Bookの章 |
|---|---|---|
| `uefi-hello` | ファームウェアに呼ばれて、一文を出すだけのUEFIアプリケーション（24行） | 第2章、第3章 |
| `uefi-loader` | ESPから `kernel.elf` を読み、メモリに置いて呼ぶローダーと、シリアルに一文を出すカーネル | 第4章〜第6章、付録B |

## 動かし方

```sh
cd uefi-hello
make        # build/esp/EFI/BOOT/BOOTX64.EFI を作る
make run    # QEMUを起動する。シリアルの出力はこの端末に出る
```

```sh
cd uefi-loader
make            # ローダー（build/BOOTX64.EFI）とカーネル（build/kernel.elf）を作る
make run-elf    # ローダー → kernel.elf
make run-linux  # ローダー → Linux（VMLINUZ= で指定。既定は /boot/vmlinuz-linux）
```

`make run-elf` では、シリアルに次の6行が出ます。カーネルは `hlt` で止まったままになるので、`Ctrl+C` で終了します。

```text
loader: uefi-loader started
loader: read \kernel.elf size 0x400
loader: PT_LOAD paddr 0x100000 filesz 0x145 memsz 0x145
loader: PT_LOAD paddr 0x101150 filesz 0x33 memsz 0x33
loader: entry 0x101150, calling ExitBootServices
kernel.elf: reached kmain, halting
```

## 観察用の切り替え

`uefi-loader/loader.c` には、挙動を確かめるための `#ifdef` が入っています。`EXTRA_CFLAGS` で渡します。切り替える前に `make clean` をしてください。

```sh
make clean
make run-elf EXTRA_CFLAGS=-DSTALE_KEY
```

| 名前 | すること |
|---|---|
| `SHOW_BASE` | ファームウェアがローダーを置いたアドレスを出す |
| `SHIFT` | カーネルを `0x100000` ではなく、ファームウェア任せのアドレスに置いて呼ぶ。`K_PIC=-fpie` と組み合わせて比べる |
| `STALE_KEY` | 1回目だけ、メモリマップを取ったあとにメモリを確保して、`ExitBootServices` を失敗させる |
| `NO_EXIT` | `ExitBootServices` を呼ばずにカーネルを呼ぶ |
| `NO_SYSV` | カーネルを呼ぶ関数ポインターから `sysv_abi` を外す |
| `NO_DEVICE_HANDLE` | `make run-linux` で、読み込んだイメージにデバイスを教えない |

`SHIFT` の比較は次のように実行します。

```sh
make clean
make run-elf EXTRA_CFLAGS=-DSHIFT               # -fno-pic のカーネル
make clean
make run-elf EXTRA_CFLAGS=-DSHIFT K_PIC=-fpie   # -fpie のカーネル
```

## 注意

- 実機では試していません。Secure Bootも試していません
- カーネルはシリアルポートを初期化していません。QEMUでは文字が出ますが、実機で出るとは限りません
- `STALE_KEY` は、失敗した `ExitBootServices` のあとに `ConOut` を呼びます。UEFIの仕様が勧めない使い方で、観察のためだけのものです

## ライセンス

MIT（[`LICENSE`](LICENSE)）
