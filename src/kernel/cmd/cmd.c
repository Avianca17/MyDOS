#include <cmd/cmd.h>

typedef struct cmd_entry
{
    const char *name;
    const char *alias;
    const char *alias2;
    cmd_fn_t run;
} cmd_entry_t;

static unsigned int multiboot_mbi;

static const cmd_entry_t commands[] = {
    {"beep", NULL, NULL, cmd_beep},
    {"cd", "Set-Location", NULL, cmd_cd},
    {"change-theme", NULL, NULL, cmd_change_theme},
    {"clear", "cls", "Clear-Host", cmd_clear},
    {"cp", "copy", "Copy-Item", cmd_cp},
    {"date", NULL, NULL, cmd_date},
    {"dhcp", "dhcpcd", NULL, cmd_dhcp},
    {"doom", NULL, NULL, cmd_doom},
    {"echo", NULL, NULL, cmd_echo},
    {"fetch", NULL, NULL, cmd_fetch},
    {"flint", NULL, NULL, cmd_flint},
    {"help", NULL, NULL, cmd_help},
    {"kp", "panic", "kernel-panic", cmd_kp},
    {"larry", NULL, NULL, cmd_larry},
    {"loadkeys", NULL, NULL, cmd_loadkeys},
    {"ls", "Get-ChildItem", "dir", cmd_ls},
    {"lsdrv", "lsblk", "Get-Drive", cmd_lsdrv},
    {"mk-mbr-part", "mk-mbr", NULL, cmd_mk_mbr_part},
    {"mkdir", "New-Directory", "md", cmd_mkdir},
    {"mkfat", "mkfs", NULL, cmd_mkfat},
    {"mkfile", "New-File", "touch", cmd_mkfile},
    {"mv", NULL, NULL, cmd_mv},
    {"ping", NULL, NULL, cmd_ping},
    {"pwd", "Get-Location", NULL, cmd_pwd},
    {"rbt", "reboot", "Restart-Computer", cmd_rbt},
    {"read", "cat", "Get-Content", cmd_read},
    {"rm", "remove", "Remove-Item", cmd_rm},
    {"set", "export", NULL, cmd_set},
    {"shlogo", NULL, NULL, cmd_shlogo},
    {"shtdwn", "poweroff", "shutdown", cmd_shtdwn},
    {"tree", NULL, NULL, cmd_tree},
    {"uptime", NULL, NULL, cmd_uptime}};

void cmd_set_mbi(unsigned int mbi)
{
    multiboot_mbi = mbi;
}

unsigned int cmd_get_mbi(void)
{
    return multiboot_mbi;
}

int cmd_run(const char *name, char *args, int *cursor_y)
{
    for (unsigned int i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    {
        if (strcmp(name, commands[i].name) == 0)
        {
            commands[i].run(args, cursor_y);
            return 1;
        }
        if (commands[i].alias && strcmp(name, commands[i].alias) == 0)
        {
            commands[i].run(args, cursor_y);
            return 1;
        }
        if (commands[i].alias2 && strcmp(name, commands[i].alias2) == 0)
        {
            commands[i].run(args, cursor_y);
            return 1;
        }
    }

    return 0;
}

char *cmd_next_token(char **input)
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

int cmd_parse_drive_root(const char *path, BYTE *volume)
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
