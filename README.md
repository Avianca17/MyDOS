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

tiny note: unfortunately, unlike other DOSes, this needs at least 128MB of ram to even boot! 128!!! im working on decreasing that number right now though.


## Download

Prebuilt ISO releases are available on the
[Releases page](https://github.com/Avianca17/MyDOS/releases).

## Features

- Custom kernel 
- VGA text console (fallback for really old hardware) and Multiboot framebuffer (custom font instead of the default VGA one!)
- Keyboard-only shell with US, German, and French layouts (more coming soon!)
- FatFs filesystem support, with FAT32 formatting as the main option, plus FAT12 and FAT16.
- ATA/IDE and AHCI SATA disk access
- DHCP, ICMP ping, DNS, TCP, and plain HTTP over Intel e1000 and Realtek RTL8139/8129 Ethernet controllers
- A package manager, Flint
- PATH-based execution for static ELF32 user binaries
- Playable id-Software DOOM port (WAD file required)
- Live installer that copies MyDOS and Limine boot files to a disk (I am very proud of this one!)

## Boot options

- **Boot LiveCD** starts the regular MyDOS shell for you to try out.
- **Boot Installer** starts the installer shell with the installation package
  loaded from the ISO.

The console uses a framebuffer (a 128x48 text grid at 1024x768) if supported
by the bootloader; otherwise, it falls back to 80x25 VGA text mode. The font's
BSD-2-Clause license is included at `/usr/share/licenses/mydos/` on the ISO and
in the installed system.

## Shell commands

Run `help` in MyDOS for the built-in command list, or `help <command>` for
command-specific help.

Shell:

- `help [command]`
- `clear [-dl|--draw-logo]`
- `echo [-c <color>|--color <color>] <text>`
- `set [PS1[=prompt]|PATH[=dirs]]` (customize the prompt and user binary search path)
- `tree [PATH]`
- `change-theme <default|matrix|ocean|sunset>`
- `loadkeys <us|de|fr|status>` (the default layout is German because that's my layout!)
- `dhcp [renew|status]`, `ping <ipv4-address> [count]`
- `flint sync`, `flint search <term>`, `flint info <name>`,
  `flint install|uninstall <name>`
- `date [-t|--time] [-d|--date] [-12|--12h]`
- `uptime [-p|--pretty] [-s|--seconds]`
- `fetch`, `shlogo`, `larry`, `beep`

Networking:
- `dhcp`, `ping`

Flint downloads its package index from http://mydos-pkgs.duckdns.org/packages.txt. Each nonempty line contains a package name, version, and full plain-HTTP archive URL, separated by spaces or tabs.
Run flint sync, then flint search <name>, flint info <name>, or flint install <name>. Flint installs package executables in `/usr/bin/` and `flint uninstall <name>` removes the named executable there, checks legacy `/bin/`, and removes the cached archive from `flint/packages/`.


Files and disks:

- `ls [path]`, `cd <path>`, `pwd`, `read <filename>`
- `mkfile <filename>`, `mkdir <dirname>`, `rm [-r|--recursive] <path>`
- `cp [-r|--recursive] <source> <destination>`, `mv <source> <destination>`
- `lsdrv`
- `mkfat -f <12|16|32> <drive>:/`
- `doom [options] [wad]`

System:

- `rbt` reboots; `shtdwn` shuts down the VM (supported in QEMU, but not on the tested real hardware)
- `kp` deliberately triggers a kernel panic for testing

There are also aliases for some commands! They're mentioned in `help <cmd>`

## Source layout

- `src/kernel/cmd/` - one file per shell command, plus the command table/dispatcher
- `src/kernel/net/` - networking core, DHCP, ARP/ICMP, DNS, TCP, HTTP, PCI, and NIC drivers
- `src/kernel/elf/` - static ELF32 loader for user binaries
- `src/kernel/shell/` - shell input/line editing, PATH lookup, and the `PS1` prompt renderer
- `src/kernel/drivers/` - VGA, keyboard, RTC, AHCI, and PC speaker drivers
- `src/programs/` - the programs themselves such as the editor and calculator
- `src/programs/doom/` - id-Software DOOM 1.10 source plus the MyDOS platform port

## Installing to a disk

Choose **Boot Installer** from the Limine menu. The installer provides 
`help`, `clear`, `lsdrv`, `mkfat`,
`mydos-strap`, `rbt`, and `shtdwn`.

The target needs an MBR partition table with a FAT32 first partition starting
at or after LBA 63. The installer does not create partitions and does not
support GPT targets. Prepare the partition table before installing, then use:

```text
lsdrv
mkfat -f 32 0:/
mydos-strap 0:/
rbt
```

Replace `0:/` with the target drive shown by `lsdrv`. `mkfat` erases and formats
the selected drive/volume. Verify the drive number before running it and use a
disposable disk or back up its contents. `mydos-strap` requires FAT32; it copies
MyDOS and Limine files and installs BIOS boot code. After it succeeds, remove
the installer media and reboot.

## Build

Requirements:

- GCC with 32-bit compilation support, GNU `make`, NASM, and GNU binutils (`ld`)
- Limine command-line tool and its BIOS/UEFI boot files
- `xorriso`, `tar`, and `dd`
- QEMU (`qemu-system-i386` or `qemu-system-x86_64`, both work) to run the ISO; `qemu-img` for the optional disk
- `mtools` for the optional `make doom-disk` target

Build the ISO file at `build/MyDOS.iso`:

```sh
make
```

The build looks up Limine's data directory with `limine --print-datadir`. If
needed, set `LIMINE_DATA_DIR` to the directory containing Limine's boot files:

```sh
make LIMINE_DATA_DIR=/path/to/limine/data
```

For most people, this might be:

```sh
make LIMINE_DATA_DIR=/usr/share/limine
```

## Run in QEMU

```sh
make run
```

`make run` attaches an Intel e1000 NIC with QEMU user-mode networking by
default. Override it with `QEMU_NET_ARGS`, for example
`QEMU_NET_ARGS='-nic user,model=rtl8139'`.

The regular LiveCD tries to mount an available disk. If it finds no recognized
filesystem, it asks whether to format the active disk as FAT32. Typing `y`
erases/formats that disk, so please use a disposable virtual disk when testing!

To attach a disposable AHCI disk image:

```sh
qemu-img create -f raw build/sata.img 500M
make run QEMU_STORAGE_ARGS='-device ich9-ahci,id=ahci -drive if=none,id=sata,file=build/sata.img,format=raw -device ide-hd,drive=sata,bus=ahci.0'
```

## DOOM

The ISO includes the DOOM engine, and the project includes official Freedoom
0.13.0 game data (`freedoom1.wad`, `freedoom2.wad`). Build the disk and boot:

```sh
make doom-disk
make run
```

In MyDOS, run `doom`. Freedoom Phase 1 is used by default; use
`doom -iwad 4:/FREEDOOM2.WAD` for Phase 2. `make run` attaches `doom.img` to a
QEMU AHCI controller so MyDOS uses its DMA driver instead of slow IDE PIO. The
image lives in the project root so `make clean` does not delete it. Override
with `DOOM_WAD=...`, `DOOM_DISK=...`, or `QEMU_STORAGE_ARGS=...`.

DOOM needs a framebuffer, so boot `build/MyDOS.iso` through Limine rather than
using direct `-kernel` boot.

## Clean up the build files

```sh
make clean
```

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

- [homu-sys](https://github.com/homu-sys) Thank you for contributing! :)
