#include <cmd/cmd.h>
#include <stddef.h>

static int str_eq(const char *a, const char *b)
{
    if (a == b)
    {
        return 1;
    }
    if (a == NULL || b == NULL)
    {
        return 0;
    }
    while (*a != '\0' && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}

static int starts_with(const char *str, const char *prefix)
{
    if (str == NULL || prefix == NULL)
    {
        return 0;
    }
    while (*prefix != '\0')
    {
        if (*str != *prefix)
        {
            return 0;
        }
        str++;
        prefix++;
    }
    return 1;
}

static void go_home(int *cursor_y)
{
    f_chdir("/");
    FRESULT cd_home = f_chdir("home");
    if (cd_home == FR_NO_PATH)
    {
        println("cd: /home is missing! :(", RED, 0, cursor_y);
        f_chdir("/");
    }
}

void cmd_cd(char *args, int *cursor_y)
{
    if (args == NULL || args[0] == '\0' || str_eq(args, "~"))
    {
        go_home(cursor_y);
        return;
    }

    if (str_eq(args, "-h") || str_eq(args, "--help"))
    {
        println("Usage: cd /path/to/directory", WHITE, 0, cursor_y);
        return;
    }

    if (starts_with(args, "~/"))
    {
        go_home(cursor_y);
        args += 2;
        if (*args == '\0')
        {
            return;
        }
    }

    FRESULT result = f_chdir(args);
    if (result == FR_NO_PATH)
    {
        println("cd: Directory not found", RED, 0, cursor_y);
    }
}