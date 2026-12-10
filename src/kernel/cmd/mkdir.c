#include <cmd/cmd.h>

void cmd_mkdir(char *args, int *cursor_y)
{
    if (args[0] == '\0')
    {
        println("Usage: mkdir <dirname>", RED, 0, cursor_y);
        return;
    }

    FRESULT result = make_dir(args);
    if (result == FR_EXIST)
    {
        println("mkdir: Directory already exists.", RED, 0, cursor_y);
    }
    else if (result != FR_OK)
    {
        println("mkdir: Could not create directory.", RED, 0, cursor_y);
    }
}
