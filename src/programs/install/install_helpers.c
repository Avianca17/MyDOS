#include "install_helpers.h"
#include "diskio.h"
#include <cmd/cmd.h>

static FATFS strap_filesystems[FF_VOLUMES];

#define BIOS_SECTOR_SIZE 512u
#define BIOS_MBR_CODE_SIZE 440u
#define BIOS_TIMESTAMP_OFFSET 218u
#define BIOS_TIMESTAMP_SIZE 6u
#define BIOS_STAGE2_START_LBA 8u
#define BIOS_STAGE2_SECTORS 55u

int parse_drive_root(const char *path, BYTE *volume)
{
    if (strlen(path) != 3 || path[0] < '0' || path[0] > '9' ||
        path[1] != ':' || path[2] != '/')
    {
        return 0;
    }

    BYTE drive = (BYTE)(path[0] - '0');
    if (drive >= FF_VOLUMES)
    {
        return 0;
    }
    *volume = drive;
    return 1;
}

FRESULT mount_fat32_volume(BYTE volume)
{
    TCHAR drive[3] = {(TCHAR)('0' + volume), ':', '\0'};
    if (disk_initialize(volume) != 0)
    {
        return FR_NOT_READY;
    }

    FRESULT result = f_mount(&strap_filesystems[volume], drive, 1);
    if (result != FR_OK)
    {
        return result;
    }
    if (strap_filesystems[volume].fs_type != FS_FAT32)
    {
        return FR_NO_FILESYSTEM;
    }
    return f_chdrive(drive);
}

static FRESULT read_boot_sector(const char *path, uint8_t sector[BIOS_SECTOR_SIZE])
{
    FIL file;
    UINT bytes_read = 0;
    FRESULT result = f_open(&file, path, FA_READ);
    if (result != FR_OK)
    {
        return result;
    }
    if (f_size(&file) != BIOS_SECTOR_SIZE)
    {
        f_close(&file);
        return FR_INVALID_OBJECT;
    }
    result = f_read(&file, sector, BIOS_SECTOR_SIZE, &bytes_read);
    FRESULT close_result = f_close(&file);
    if (result != FR_OK)
    {
        return result;
    }
    if (bytes_read != BIOS_SECTOR_SIZE)
    {
        return FR_DISK_ERR;
    }
    return close_result;
}

FRESULT install_bios_bootloader(BYTE target)
{
    uint8_t boot_sector[BIOS_SECTOR_SIZE];
    uint8_t mbr[BIOS_SECTOR_SIZE];
    uint8_t stage2_sector[BIOS_SECTOR_SIZE];
    uint8_t timestamp[BIOS_TIMESTAMP_SIZE];
    FIL stage2_file;
    UINT bytes_read;
    FRESULT result;

    result = read_boot_sector("/boot/limine/limine-bios-mbr.bin", boot_sector);
    if (result != FR_OK)
    {
        return result;
    }
    if (boot_sector[510] != 0x55 || boot_sector[511] != 0xAA)
    {
        return FR_INVALID_OBJECT;
    }

    result = f_open(&stage2_file, "/boot/limine/limine-bios-stage2.bin", FA_READ);
    if (result != FR_OK)
    {
        return result;
    }
    if (f_size(&stage2_file) != BIOS_STAGE2_SECTORS * BIOS_SECTOR_SIZE)
    {
        f_close(&stage2_file);
        return FR_INVALID_OBJECT;
    }

    if (disk_read(target, mbr, 0, 1) != RES_OK)
    {
        f_close(&stage2_file);
        return FR_DISK_ERR;
    }
    if (mbr[510] != 0x55 || mbr[511] != 0xAA)
    {
        f_close(&stage2_file);
        return FR_INVALID_OBJECT;
    }

    uint8_t *first_partition = mbr + 446;
    uint32_t partition_start = (uint32_t)first_partition[8] |
                               ((uint32_t)first_partition[9] << 8) |
                               ((uint32_t)first_partition[10] << 16) |
                               ((uint32_t)first_partition[11] << 24);
    if ((first_partition[4] != 0x0B && first_partition[4] != 0x0C) ||
        partition_start < 63u)
    {
        f_close(&stage2_file);
        return FR_INVALID_OBJECT;
    }
    int active_partition_found = 0;
    for (unsigned int i = 0; i < 4; i++)
    {
        uint8_t *partition = mbr + 446u + i * 16u;
        uint32_t start = (uint32_t)partition[8] |
                         ((uint32_t)partition[9] << 8) |
                         ((uint32_t)partition[10] << 16) |
                         ((uint32_t)partition[11] << 24);
        if (partition[0] != 0 && partition[0] != 0x80)
        {
            f_close(&stage2_file);
            return FR_INVALID_OBJECT;
        }
        active_partition_found |= partition[0] == 0x80;
        if (partition[4] != 0 && start < BIOS_STAGE2_START_LBA + BIOS_STAGE2_SECTORS)
        {
            f_close(&stage2_file);
            return FR_INVALID_OBJECT;
        }
    }

    for (unsigned int sector = 0; sector < BIOS_STAGE2_SECTORS; sector++)
    {
        bytes_read = 0;
        result = f_read(&stage2_file, stage2_sector, BIOS_SECTOR_SIZE, &bytes_read);
        if (result != FR_OK || bytes_read != BIOS_SECTOR_SIZE)
        {
            f_close(&stage2_file);
            return result == FR_OK ? FR_DISK_ERR : result;
        }
        if (disk_write(target, stage2_sector, BIOS_STAGE2_START_LBA + sector, 1) != RES_OK)
        {
            f_close(&stage2_file);
            return FR_DISK_ERR;
        }
    }
    result = f_close(&stage2_file);
    if (result != FR_OK)
    {
        return result;
    }

    memcpy(timestamp, mbr + BIOS_TIMESTAMP_OFFSET, sizeof(timestamp));
    memcpy(mbr, boot_sector, BIOS_MBR_CODE_SIZE);
    memcpy(mbr + BIOS_TIMESTAMP_OFFSET, timestamp, sizeof(timestamp));
    if (!active_partition_found)
    {
        mbr[446] = 0x80;
    }
    mbr[446u + 4u] = 0xEF;
    if (disk_write(target, mbr, 0, 1) != RES_OK ||
        disk_ioctl(target, CTRL_SYNC, 0) != RES_OK)
    {
        return FR_DISK_ERR;
    }
    return FR_OK;
}

#define INSTALL_PATH_SIZE 256u

static FRESULT make_path_directories(const char *path, int include_last)
{
    char directory[INSTALL_PATH_SIZE];
    unsigned int length = (unsigned int)strlen(path);
    if (length == 0 || length >= sizeof(directory))
    {
        return FR_INVALID_NAME;
    }
    memcpy(directory, path, length + 1);
    if (directory[0] != '/')
    {
        return FR_INVALID_NAME;
    }
    for (unsigned int i = 1; i <= length; i++)
    {
        if (directory[i] == '/' || directory[i] == '\0')
        {
            char saved = directory[i];
            if (saved == '\0' && !include_last)
            {
                break;
            }
            directory[i] = '\0';
            if (directory[1] != '\0')
            {
                FRESULT result = f_mkdir(directory);
                if (result != FR_OK && result != FR_EXIST)
                {
                    return result;
                }
            }
            directory[i] = saved;
        }
    }
    return FR_OK;
}

static FRESULT install_module_file(const uint8_t *data, uint32_t size, const char *path)
{
    FRESULT result = make_path_directories(path, 0);
    if (result != FR_OK)
    {
        return result;
    }
    FIL file;
    result = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
    if (result != FR_OK)
    {
        return result;
    }
    uint32_t offset = 0;
    while (offset < size)
    {
        UINT chunk = size - offset > 512u ? 512u : (UINT)(size - offset);
        UINT written = 0;
        result = f_write(&file, data + offset, chunk, &written);
        if (result != FR_OK || written != chunk)
        {
            if (result == FR_OK)
            {
                result = FR_DISK_ERR;
            }
            break;
        }
        offset += chunk;
    }
    FRESULT close_result = f_close(&file);
    return result == FR_OK ? close_result : result;
}

static FRESULT install_system_files(const mydos_boot_module_t *modules,
                                    uint32_t module_count)
{
    static const char command_prefix[] = "mydos-command:";
    static const char license_prefix[] = "mydos-license:";
    unsigned int installed = 0;
    if (modules == 0 || module_count == 0)
    {
        return FR_NO_FILE;
    }
    for (uint32_t i = 0; i < module_count; i++)
    {
        const mydos_boot_module_t *module = &modules[i];
        if (module->command_line == 0 || module->end <= module->start)
        {
            continue;
        }
        const char *name = (const char *)(uintptr_t)module->command_line;
        const char *directory;
        unsigned int prefix_length;
        if (strncmp(name, command_prefix, sizeof(command_prefix) - 1) == 0)
        {
            prefix_length = sizeof(command_prefix) - 1;
            directory = "/usr/bin/";
        }
        else if (strncmp(name, license_prefix, sizeof(license_prefix) - 1) == 0)
        {
            prefix_length = sizeof(license_prefix) - 1;
            directory = "/usr/share/licenses/terminus/";
        }
        else
        {
            continue;
        }
        if (name[prefix_length] == '\0')
        {
            return FR_INVALID_NAME;
        }
        const char *filename = name + prefix_length;
        for (const char *character = filename; *character != '\0'; character++)
        {
            if (*character == '/' || *character == '\\' || *character == ':')
            {
                return FR_INVALID_NAME;
            }
        }
        char path[INSTALL_PATH_SIZE];
        unsigned int filename_length = (unsigned int)strlen(filename);
        unsigned int directory_length = (unsigned int)strlen(directory);
        if (filename_length + directory_length >= sizeof(path))
        {
            return FR_INVALID_NAME;
        }
        memcpy(path, directory, directory_length);
        memcpy(path + directory_length, filename, filename_length + 1);
        FRESULT result = install_module_file(
            (const uint8_t *)(uintptr_t)module->start,
            module->end - module->start, path);
        if (result != FR_OK)
        {
            return result;
        }
        installed++;
    }
    return installed == 0 ? FR_NO_FILE : FR_OK;
}

static void installer_fatfs_error(const char *message, FRESULT result,
                                  int *cursor_y)
{
    char code[32];
    itoanum((unsigned int)result, code);
    println(message, RED, 0, cursor_y);
    print("FATFS error code: ", LIGHT_GREY, 0, *cursor_y);
    println(code, WHITE, 18, cursor_y);
}

static char *next_token(char **input)
{
    while (**input == ' ')
    {
        (*input)++;
    }
    if (**input == '\0')
    {
        return 0;
    }

    char *token = *input;
    while (**input != '\0' && **input != ' ')
    {
        (*input)++;
    }
    if (**input != '\0')
    {
        **input = '\0';
        (*input)++;
    }
    return token;
}

void run_installer_command(char *line, const mydos_boot_module_t *modules, uint32_t module_count, int *cursor_y)
{
    char *arguments = line;
    char *cmd = next_token(&arguments);
    if (cmd == 0)
    {
        return;
    }

    if (strcmp(cmd, "lsdrv") == 0 || strcmp(cmd, "lsblk") == 0)
    {
        if (next_token(&arguments) != 0)
        {
            println("Usage: lsdrv", RED, 0, cursor_y);
        }
        else
        {
            list_drives(cursor_y);
        }
        return;
    }

    if (strcmp(cmd, "mkfat") == 0)
    {
        char *format_flag = next_token(&arguments);
        char *filesystem = next_token(&arguments);
        char *path = next_token(&arguments);
        BYTE volume;
        int fat_version = 0;

        if (format_flag == 0 || filesystem == 0 || path == 0 ||
            next_token(&arguments) != 0 ||
            strcmp(format_flag, "-f") != 0 ||
            !parse_drive_root(path, &volume))
        {
            println("Usage: mkfat -f <12|16|32> <drive>:/", RED, 0, cursor_y);
            return;
        }

        if (strcmp(filesystem, "12") == 0)
        {
            fat_version = 12;
        }
        else if (strcmp(filesystem, "16") == 0)
        {
            fat_version = 16;
        }
        else if (strcmp(filesystem, "32") == 0)
        {
            fat_version = 32;
        }
        else
        {
            println("Usage: mkfat -f <12|16|32> <drive>:/", RED, 0, cursor_y);
            return;
        }

        char drive_path[4] = {(char)('0' + volume), ':', '/', '\0'};
        print("Formatting drive ", WHITE, 0, *cursor_y);
        print(drive_path, WHITE, 17, *cursor_y);
        print(" as FAT", WHITE, 20, *cursor_y);
        print(filesystem, WHITE, 27, *cursor_y);
        println("; all data will be erased.", RED, 29, cursor_y);
        FRESULT result = fs_format_volume_type(volume, fat_version);
        if (result != FR_OK)
        {
            installer_fatfs_error("mkfat: formatting failed.", result, cursor_y);
        }
        else
        {
            print("mkfat: FAT", WHITE, 0, *cursor_y);
            print(filesystem, WHITE, 10, *cursor_y);
            println(" format complete.", WHITE, 12, cursor_y);
        }
        return;
    }

    if (strcmp(cmd, "install-boot-code") == 0)
    {
        char *path = next_token(&arguments);
        BYTE volume;

        if (path == 0 || next_token(&arguments) != 0 || !parse_drive_root(path, &volume))
        {
            println("Usage: install-boot-code <drive>:/", RED, 0, cursor_y);
            return;
        }

        FRESULT result = mount_fat32_volume(volume);
        if (result != FR_OK)
        {
            if (result == FR_NO_FILESYSTEM)
            {
                println("install-boot-code: target is not FAT32, format it first.", RED, 0, cursor_y);
            }
            else
            {
                installer_fatfs_error("install-boot-code: could not mount target.", result, cursor_y);
            }
            return;
        }
        println("Installing the required boot code...", WHITE, 0, cursor_y);
        result = install_bios_bootloader(volume);
        if (result != FR_OK)
        {
            installer_fatfs_error("install-boot-code: Couldn't install the boot code :/", result, cursor_y);
            return;
        }
        println("All done!", WHITE, 0, cursor_y);
        return;
    }
    if (strcmp(cmd, "iorc") == 0)
    {
        char *path = next_token(&arguments);
        BYTE volume;

        if (path == 0 || next_token(&arguments) != 0 || !parse_drive_root(path, &volume))
        {
            println("Usage: iorc <drive>:/", RED, 0, cursor_y);
            return;
        }

        FRESULT result = mount_fat32_volume(volume);
        if (result != FR_OK)
        {
            if (result == FR_NO_FILESYSTEM)
            {
                println("iorc: target is not FAT32, format it first.", RED, 0, cursor_y);
            }
            else
            {
                installer_fatfs_error("iorc: could not mount target.", result, cursor_y);
            }
            return;
        }

        println("Installing system commands and license...", WHITE, 0, cursor_y);
        result = install_system_files(modules, module_count);
        if (result != FR_OK)
        {
            installer_fatfs_error("iorc: could not install core commands.", result, cursor_y);
            return;
        }

        char drive_label[8] = {
            (char)('0' + volume), ':', 'M', 'Y', 'D', 'O', 'S', '\0'};
        result = f_setlabel(drive_label);
        if (result == FR_OK)
        {
            println("Drive label set to MYDOS.", WHITE, 0, cursor_y);
        }
        else
        {
            installer_fatfs_error("iorc: installed files, but could not set drive label.",
                                  result, cursor_y);
        }

        println("System commands and license installed.", WHITE, 0, cursor_y);
        return;
    }

    if (strcmp(cmd, "shtdwn") == 0)
    {
        shutdown();
    }
    if (strcmp(cmd, "rbt") == 0)
    {
        if (next_token(&arguments) != 0)
        {
            println("You really don't need any arguments.", RED, 0, cursor_y);
            return;
        }
        __asm__ volatile("movb $0xFE, %%al\n\t"
                         "outb %%al, $0x64\n\t"
                         :
                         :
                         : "al");
        return;
    }

    if (cmd_run(cmd, arguments, cursor_y))
    {
        return;
    }

    println("Unknown command.", RED, 0, cursor_y);
}
