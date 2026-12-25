#include <cmd/cmd.h>

#define MKDIR_PATH_MAX 256u

static FRESULT mkdir_parents(char *path)
{
    unsigned int length = (unsigned int)strlen(path);
    if (length == 0 || length >= MKDIR_PATH_MAX)
    {
        return FR_INVALID_NAME;
    }

    for (unsigned int i = 0; i <= length; i++)
    {
        if (path[i] != '/' && path[i] != '\\' && path[i] != '\0')
        {
            continue;
        }
        if (i == 0 || (i == 2 && path[1] == ':'))
        {
            continue;
        }

        char saved = path[i];
        path[i] = '\0';
        FRESULT result = make_dir(path);
        if (result == FR_EXIST)
        {
            FILINFO info;
            result = f_stat(path, &info);
            if (result == FR_OK && (info.fattrib & AM_DIR) == 0)
            {
                result = FR_DENIED;
            }
        }
        path[i] = saved;
        if (result != FR_OK)
        {
            return result;
        }
    }
    return FR_OK;
}

void cmd_mkdir(char *args, int *cursor_y)
{
    char *input = args;
    char *first = cmd_next_token(&input);
    int parents = 0;
    char *path = first;

    if (first != 0 && (strcmp(first, "-p") == 0 || strcmp(first, "--parents") == 0))
    {
        parents = 1;
        path = cmd_next_token(&input);
    }

    if (path == 0 || cmd_next_token(&input) != 0)
    {
        println(parents ? "Usage: mkdir -p <dirname>" : "Usage: mkdir <dirname>", RED, 0, cursor_y);
        return;
    }

    FRESULT result = parents ? mkdir_parents(path) : make_dir(path);
    if (result == FR_EXIST)
    {
        println("mkdir: Directory already exists.", RED, 0, cursor_y);
    }
    else if (result != FR_OK)
    {
        println("mkdir: Could not create directory.", RED, 0, cursor_y);
    }
}
