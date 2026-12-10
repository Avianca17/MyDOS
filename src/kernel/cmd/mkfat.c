#include <cmd/cmd.h>

void cmd_mkfat(char *args, int *cursor_y)
{
    char *arguments = args;
    char *format_flag = cmd_next_token(&arguments);
    char *filesystem = cmd_next_token(&arguments);
    char *path = cmd_next_token(&arguments);
    BYTE volume;
    int fat_version;

    if (format_flag == 0 || filesystem == 0 || path == 0 ||
        cmd_next_token(&arguments) != 0 ||
        strcmp(format_flag, "-f") != 0 ||
        !cmd_parse_drive_root(path, &volume))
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
    print(drive_path, WHITE, 18, *cursor_y);
    print(" as FAT", WHITE, 20, *cursor_y);
    print(filesystem, YELLOW, 27, *cursor_y);
    println("; all data will be erased.", RED, 29, cursor_y);

    FRESULT result = fs_format_volume_type(volume, fat_version);
    if (result != FR_OK)
    {
        char code[32];
        itoanum((unsigned int)result, code);
        print("mkfat: formatting failed.", RED, 0, *cursor_y);
        print("FATFS error code: ", RED, 0, *cursor_y);
        println(code, WHITE, 18, cursor_y);
    }
    else
    {
        print("mkfat: FAT", WHITE, 0, *cursor_y);
        print(filesystem, WHITE, 10, *cursor_y);
        println(" format complete.", WHITE, 12, cursor_y);
    }
}
