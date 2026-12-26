# Welcome to MyDOS!

MyDOS is a hobby operating system for 32 bit x86 PCs, written mostly in C and
assembly. It boots with Limine on both BIOS and UEFI systems and is designed
to run in emulators such as QEMU, VirtualBox, VMware, and 86Box.

![MyDOS](img/readme/readmeimg.png)
![A quick fetch](img/readme/fetch.png)

## Get MyDOS

Download a prebuilt ISO from [GitHub Releases](https://github.com/Avianca17/MyDOS/releases).
For installation instructions, see the [MyDOS Wiki](https://avianca17.github.io/install.html).

## Build and run

The build requires GCC with 32-bit support, GNU make, NASM, GNU binutils,
Limine and its boot files, and `xorriso`.

```sh
make
make run
```

The ISO is written to `build/MyDOS.iso`. QEMU uses an e1000 network adapter by
default. To use an RTL8139 adapter instead:

```sh
make run QEMU_NET_ARGS='-nic user,model=rtl8139'
```

## Using the system

Run `help` in the shell to see available commands, or `help <command>` for
details about the specified command. The shell includes command history, arrow-key editing, and Tab
completion (new in 0.8). MyDOS also has a package manager! Flint, you can learn
more about it by running `flint help`.

## Getting packages

Flint reads its package index from
[packages.txt](http://mydos-pkgs.duckdns.org/packages.txt). Each nonempty line
contains a package name, version, category, and archive URL. 

Sync the index, then search for and install packages:
```sh
flint sync
flint search limine
flint info limine
flint install limine
```

Installed programs are placed in `/usr/bin`. Flint also supports `uninstall`,
`fetch`, `source`, and `pkg-clean`.

## Contributors

- [homu-sys](https://github.com/homu-sys) Thanks a lot!
