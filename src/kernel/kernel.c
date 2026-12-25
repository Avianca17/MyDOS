#include <mydos.h>

// GRUB's Multiboot v1 handoff uses these flag bits to mark optional fields.
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002u
#define MULTIBOOT_INFO_CMDLINE 0x00000004u
#define MULTIBOOT_INFO_MODULES 0x00000008u

static int multiboot_installer_requested(unsigned int magic, unsigned int mbi)
{
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC || mbi == 0)
    {
        return 0;
    }

    // The command-line pointer is word 4 in the v1 boot-info structure.
    const uint32_t *info = (const uint32_t *)(uintptr_t)mbi;
    if ((info[0] & MULTIBOOT_INFO_CMDLINE) == 0 || info[4] == 0)
    {
        return 0;
    }

    return strcmp((const char *)(uintptr_t)info[4], "installer") == 0;
}

static const char *format_error_message(FRESULT result)
{
    switch (result)
    {
    case FR_DISK_ERR:
        return "FAT32 format failed: disk I/O error. :(";
    case FR_NOT_READY:
        return "FAT32 format failed: disk not ready. :(";
    case FR_WRITE_PROTECTED:
        return "FAT32 format failed: disk is write-protected. :(";
    case FR_MKFS_ABORTED:
        return "FAT32 format failed: disk could not be formatted. :(";
    default:
        return "FAT32 format failed: filesystem error. :(";
    }
}

void KernelEntryPoint(unsigned int magic, unsigned int mbi)
{
    gdt_init();
    idt_init();
    fpu_init();
    keyboard_load_layout("de");

    vga_init_multiboot(mbi);
    clear_screen();

    // Keep installer startup separate so it never triggers the shell's auto-format prompt.
    if (multiboot_installer_requested(magic, mbi))
    {
        const uint32_t *info = (const uint32_t *)(uintptr_t)mbi;
        const mydos_boot_module_t *modules = 0;
        uint32_t module_count = 0;
        if ((info[0] & MULTIBOOT_INFO_MODULES) != 0 && info[5] != 0 && info[6] != 0 &&
            info[5] <= (0xFFFFFFFFu - info[6]) / sizeof(mydos_boot_module_t))
        {
            module_count = info[5];
            modules = (const mydos_boot_module_t *)(uintptr_t)info[6];
        }
        installer_main(modules, module_count);
        return;
    }

    print_logo();

    int cursor_y = 7;

    FRESULT fs_result = fs_init();

    if (fs_result == FR_NO_FILESYSTEM)
    {
        println("No recognized filesystem. Format this disk to FAT32? [y/N]", YELLOW, 0, &cursor_y);

        int answer;
        do
        {
            answer = keyboard_getchar();
        } while (answer != 'y' && answer != 'Y' && answer != 'n' && answer != 'N');

        if (answer == 'y' || answer == 'Y')
        {
            fs_result = fs_format();
            if (fs_result != FR_OK)
            {
                println(format_error_message(fs_result), RED, 0, &cursor_y);
            }
        }
        else
        {
            println("Disk left unchanged. :)", WHITE, 0, &cursor_y);
        }
    }
    else if (fs_result == FR_NOT_READY)
    {
        println("No usable disk detected. :(", RED, 0, &cursor_y);
    }
    else if (fs_result != FR_OK)
    {
        println("Unfortunately, MyDOS could not access the disk. :(", RED, 0, &cursor_y);
    }

    // If the filesystem is ready, start the shell.
    if (fs_result == FR_OK)
    {
        shell_run(mbi, cursor_y);
    }
    // Warn the user if the filesystem is not ready, but still start the shell.
    else
    {
        println("Warning: The filesystem is not ready. Some commands may fail.", YELLOW, 0, &cursor_y);
        shell_run(mbi, cursor_y);
    }
}

void scrl(int *cursor_y)
{
    (*cursor_y)++;
    scroll_screen(cursor_y);
}
