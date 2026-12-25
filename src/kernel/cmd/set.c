#include <cmd/cmd.h>
#include <shell/env.h>
#include <shell/prompt.h>

void cmd_set(char *args, int *cursor_y)
{
    while (*args == ' ')
    {
        args++;
    }

    if (*args == '\0')
    {
        print("PS1=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_get_ps1(), WHITE, 4, cursor_y);
        print("PATH=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_env_get_path(), WHITE, 5, cursor_y);
        print("HOSTNAME=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_env_get_hostname(), WHITE, 10, cursor_y);
        print("USER=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_env_get_username(), WHITE, 5, cursor_y);
        return;
    }

    char *separator = strchr(args, '=');
    if (separator != 0)
    {
        *separator = '\0';
        char *value = separator + 1;

        if (strcmp(args, "PS1") == 0)
        {
            shell_set_ps1(value);
            println("set: PS1 updated", GREEN, 0, cursor_y);
        }
        else if (strcmp(args, "PATH") == 0)
        {
            shell_env_set_path(value);
            println("set: PATH updated", GREEN, 0, cursor_y);
        }
        else if (strcmp(args, "HOSTNAME") == 0)
        {
            shell_env_set_hostname(value);
            FRESULT result = shell_env_save_hostname();
            println(result == FR_OK ? "set: HOSTNAME updated" :
                                      "set: could not write /etc/hostname",
                   result == FR_OK ? GREEN : RED, 0, cursor_y);
        }
        else if (strcmp(args, "USER") == 0)
        {
            shell_env_set_username(value);
            FRESULT result = shell_env_save_username();
            println(result == FR_OK ? "set: USER updated" :
                                      "set: could not write /etc/username",
                   result == FR_OK ? GREEN : RED, 0, cursor_y);
        }
        else
        {
            print("set: unknown variable ", RED, 0, *cursor_y);
            println(args, WHITE, 22, cursor_y);
        }
        return;
    }

    if (strcmp(args, "PS1") == 0)
    {
        print("PS1=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_get_ps1(), WHITE, 4, cursor_y);
    }
    else if (strcmp(args, "PATH") == 0)
    {
        print("PATH=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_env_get_path(), WHITE, 5, cursor_y);
    }
    else if (strcmp(args, "HOSTNAME") == 0)
    {
        print("HOSTNAME=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_env_get_hostname(), WHITE, 10, cursor_y);
    }
    else if (strcmp(args, "USER") == 0)
    {
        print("USER=", LIGHT_CYAN, 0, *cursor_y);
        println(shell_env_get_username(), WHITE, 5, cursor_y);
    }
    else
    {
        print("set: unknown variable ", RED, 0, *cursor_y);
        println(args, WHITE, 22, cursor_y);
    }
}
