#include <mydos.h>
#include <shell/env.h>

static char shell_path[SHELL_PATH_MAX] = ".:/usr/bin";
static char shell_hostname[SHELL_HOSTNAME_MAX] = "MyDOS";
static char shell_username[SHELL_USERNAME_MAX] = "root";

const char *shell_env_get_path(void)
{
    return shell_path;
}

void shell_env_set_path(const char *path)
{
    uint32_t position = 0;
    if (path == 0)
    {
        path = "";
    }
    while (*path != '\0' && position + 1 < sizeof(shell_path))
    {
        shell_path[position++] = *path++;
    }
    shell_path[position] = '\0';
}

const char *shell_env_get_hostname(void)
{
    return shell_hostname;
}

const char *shell_env_get_username(void)
{
    return shell_username;
}

static void trim_config_line(char *text)
{
    unsigned int length = (unsigned int)strlen(text);
    while (length > 0 &&
           (text[length - 1] == '\n' || text[length - 1] == '\r' ||
            text[length - 1] == ' ' || text[length - 1] == '\t'))
    {
        text[--length] = '\0';
    }
}

void shell_env_set_hostname(const char *hostname)
{
    unsigned int position = 0;
    if (hostname == 0)
    {
        hostname = "";
    }
    while (*hostname != '\0' && position + 1 < sizeof(shell_hostname))
    {
        shell_hostname[position++] = *hostname++;
    }
    shell_hostname[position] = '\0';
}

void shell_env_set_username(const char *username)
{
    unsigned int position = 0;
    if (username == 0)
    {
        username = "";
    }
    while (*username != '\0' && position + 1 < sizeof(shell_username))
    {
        shell_username[position++] = *username++;
    }
    shell_username[position] = '\0';
}

void shell_env_load_config(void)
{
    char value[SHELL_HOSTNAME_MAX];
    if (fs_read_text_file("/etc/hostname", value, sizeof(value)) == FR_OK)
    {
        trim_config_line(value);
        if (value[0] != '\0')
        {
            shell_env_set_hostname(value);
        }
    }

    if (fs_read_text_file("/etc/username", value, sizeof(value)) == FR_OK)
    {
        trim_config_line(value);
        if (value[0] != '\0')
        {
            shell_env_set_username(value);
        }
    }
}

FRESULT shell_env_save_hostname(void)
{
    return fs_write_text_file("/etc/hostname", shell_hostname);
}

FRESULT shell_env_save_username(void)
{
    return fs_write_text_file("/etc/username", shell_username);
}

