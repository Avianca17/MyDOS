# Welcome to MyDOS!

MyDOS is my x86_64 hobby OS, written mainly in C and assembly. It is inspired by
FreeDOS, MS-DOS, the Linux kernel, and an operating system written by a friend.
It uses Limine as its bootloader and boots through the Multiboot 1 protocol. The
ISO supports both Legacy BIOS and UEFI. MyDOS runs in QEMU, VirtualBox, VMware,
and 86Box.

![MyDOS running in VirtualBox](readmeimg.png)

It has also been tested on real hardware. On the tested hardware, these currently work:

- Keyboard
- Framebuffer
- Networking
- Most built-in commands
- Reboot

These do not currently work on the tested hardware:

- Beep
- Disk access
- Filesystem-related commands
- The package manager (Flint)
- DOOM
- Shutdown

## Download

Prebuilt ISO releases are available on the
[GitHub Releases page](https://github.com/Avianca17/MyDOS/releases). For the installation guide
and other information, see the [MyDOS Wiki](https://github.com/Avianca17/MyDOS/wiki).

## Build and run

Build the ISO with:

```sh
make
```

The ISO is saved in `build/MyDOS.iso`. The build needs GCC with 32-bit compilation
support, GNU make, NASM, GNU binutils, Limine and its boot files, and `xorriso`.
By default, the Makefile gets Limine's data directory from
`limine --print-datadir`. Set it explicitly if needed:

```sh
make LIMINE_DATA_DIR=/path/to/limine/data
```

Run the ISO in QEMU:

```sh
make run
```

QEMU starts with an Intel e1000 NIC and user-mode networking. To select a
Realtek adapter, for example:

```sh
make run QEMU_NET_ARGS='-nic user,model=rtl8139'
```

To attach a disposable AHCI disk image:

```sh
qemu-img create -f raw build/disk.img 500M
make run QEMU_STORAGE_ARGS='-device ich9-ahci,id=ahci -drive if=none,id=sata,file=build/disk.img,format=raw -device ide-hd,drive=sata,bus=ahci.0'
```

`make clean` removes the `build/` directory.

## Shell

The shell supports Left/Right cursor movement, Up/Down command history, and Tab
completion for built-in commands, installed programs, and filesystem paths.
Run `help` for the live command list and `help <command>` for command help.

Built-in commands include `cd`, `change-theme`, `cp`, `dhcp`, `flint`, `kp`,
`larry`, `loadkeys`, `mascot`, `ls`, `lsdrv`, `mk-mbr-part`, `mkdir`, `mkfat`, `mkfile`,
`mv`, `ping`, `pwd`, `rbt`, `read`, `rm`, `set`, `shtdwn`, and `tree`. Some
commands have aliases and `help` shows them.

The default keyboard layout is German. Use `loadkeys us`, `loadkeys de`, or
`loadkeys fr` to switch layouts, or for a more permanent solution edit `/etc/keyboard`. `set` can show or change `PS1`, `PATH`,
`HOSTNAME`, and `USER`. Prompt escape codes include `\h` for hostname, `\u` for
username, `\w` for the full working directory, `\W` for its last component,
and `\$` for the prompt marker.

Examples:

```text
mkdir -p /boot/limine
set PS1=\u@\h:\W\$
flint sync
flint search limine
```

## Install to a disk
See the [MyDOS Wiki](https://github.com/Avianca17/MyDOS/wiki) to see how to install MyDOS onto a disk.

## Flint packages

Flint downloads its package index from
[mydos-pkgs.duckdns.org/packages.txt](http://mydos-pkgs.duckdns.org/packages.txt).
Each nonempty index line contains a package name, version, category, and archive
URL. Use `flint sync`, then `flint search <term>`, `flint info <name>`, and
`flint install <name>`. Installed programs go in `/usr/bin`; Flint also supports
`uninstall`, `fetch`, `source`, and `pkg-clean`.

## Source tree

- `src/kernel/cmd/` — kernel command implementations and dispatcher
- `src/kernel/drivers/` — display, keyboard, RTC, disk, and audio drivers
- `src/kernel/net/` — network stack and device drivers
- `src/kernel/elf/` — static ELF32 program loader
- `src/kernel/shell/` — shell, prompt, environment, history, and completion
- `src/programs/install/` — live installer and install helpers
- `src/programs/user/` — user programs, including commands in `sys/`
- `src/fs/fatfs/` — FatFs source and configuration

## How to get the required packages:

For Ubuntu/Mint/Debian:

```sh
sudo apt update
sudo apt install build-essential gcc-multilib nasm xorriso tar coreutils qemu-system-x86 qemu-utils limine mtools

```

For Arch/Arch-based distros (like Artix, CachyOS, ...):

```sh
sudo pacman -S base-devel nasm xorriso tar coreutils qemu-full limine mtools

```

For Gentoo Linux:

```sh
sudo emerge --ask sys-devel/base-devel dev-lang/nasm sys-apps/xorriso app-arch/tar sys-apps/coreutils app-emulation/qemu sys-boot/limine sys-fs/mtools
```
For Void Linux:

```sh
sudo xbps-install -S base-devel nasm xorriso tar coreutils qemu-system-i386 limine mtools
```

For Exherbo Linux:

```sh
sudo cave resolve -x \
  sys-devel/gcc sys-devel/make sys-devel/binutils \
  dev-lang/nasm \
  sys-apps/xorriso \
  app-arch/tar \
  sys-apps/coreutils \
  app-emulation/qemu \
  sys-boot/limine \
  sys-fs/mtools
```

For the BSDs:

Package names and 32-bit compiler support vary between BSD releases. If
`limine` is not available through the package manager, install Limine and its
boot files manually, then set `LIMINE_DATA_DIR` when building.

For FreeBSD:

```sh
doas pkg install gcc gmake nasm xorriso qemu limine
```

For OpenBSD:

```sh
doas pkg_add gcc gmake nasm libisoburn qemu limine
```

For NetBSD:

```sh
doas pkgin install gcc gmake nasm libisoburn qemu limine
```

On NetBSD, you can use `pkgin -y --getbinpkg install ...` to prefer
precompiled binary packages for large downloads.

For Windows:
Using [MSYS2](https://www.msys2.org/) (UCRT64 environment):

```sh
pacman -S base-devel mingw-w64-ucrt-x86_64-toolchain nasm mtools xorriso qemu

```

If you use a different OS, search it online!

## Contributors

- [homu-sys](https://github.com/homu-sys) Thank you so much for contributing! :)
