#include <mydos.h>
#include <shell/env.h>
#include <shell/prompt.h>

static char shell_path[SHELL_PATH_MAX] = ".:/usr/bin";
static char shell_hostname[SHELL_HOSTNAME_MAX] = "MyDOS";
static char shell_username[SHELL_USERNAME_MAX] = "root";
static char shell_motd[SHELL_MOTD_MAX] = "Welcome to MyDOS!";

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

static char *trim_spaces(char *text)
{
    while (*text == ' ' || *text == '\t')
        text++;

    unsigned int length = (unsigned int)strlen(text);
    while (length > 0 &&
           (text[length - 1] == ' ' || text[length - 1] == '\t'))
        text[--length] = '\0';

    return text;
}

static void shell_env_set_motd(const char *motd)
{
    if (motd == 0)
    {
        motd = "";
    }

    unsigned int length = (unsigned int)strlen(motd);
    if (length >= 2 &&
        ((motd[0] == '\'' && motd[length - 1] == '\'') ||
         (motd[0] == '"' && motd[length - 1] == '"')))
    {
        motd++;
        length -= 2;
    }

    unsigned int position = 0;
    while (position < length && position + 1 < sizeof(shell_motd))
    {
        shell_motd[position] = motd[position];
        position++;
    }
    shell_motd[position] = '\0';
}


static void parse_configuration_line(char *line)
{
    line = trim_spaces(line);

    if (*line == '\0' || *line == '#' || *line == ';')
        return;

    char *eq = strchr(line, '=');
    if (eq == 0)
        return;

    *eq = '\0';
    char *key = trim_spaces(line);
    char *value = eq + 1;
    while (*value == ' ' || *value == '\t')
        value++;

    unsigned int length = (unsigned int)strlen(value);
    char quote = value[0];

    if ((quote == '"' || quote == '\'') &&
        length >= 2 && value[length - 1] == quote)
    {
        value[length - 1] = '\0';
        value++;
    }
    else
    {
        while (length > 0 &&
               (value[length - 1] == ' ' || value[length - 1] == '\t' ||
                value[length - 1] == '\r' || value[length - 1] == '\n'))
        {
            value[--length] = '\0';
        }
    }

    if (strcmp(key, "hostname") == 0)
        shell_env_set_hostname(value);
    if (strcmp(key, "username") == 0)
        shell_env_set_username(value);
    if (strcmp(key, "theme") == 0)
        change_theme(value);
    if (strcmp(key, "keyboard") == 0)
        keyboard_load_layout(value);
    if (strcmp(key, "path") == 0)
        shell_env_set_path(value);
    if (strcmp(key, "ps1") == 0)
        shell_set_ps1(value);
    if (strcmp(key, "motd") == 0)
        shell_env_set_motd(value);
}

const char *shell_env_get_hostname(void)
{
    return shell_hostname;
}

const char *shell_env_get_username(void)
{
    return shell_username;
}

const char *shell_env_get_motd(void)
{
    return shell_motd;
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
    char config[SHELL_CONFIG_MAX];

    if (fs_read_text_file("/etc/mydos/configuration.conf",
                          config, sizeof(config)) != FR_OK)
        return;

    char *line = config;
    while (*line != '\0')
    {
        char *next = line;
        while (*next != '\0' && *next != '\n')
            next++;

        if (*next == '\n')
            *next++ = '\0';

        trim_config_line(line);
        parse_configuration_line(line);
        line = next;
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

