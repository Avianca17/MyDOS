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
    {"cd", "Set-Location", NULL, cmd_cd},
    {"change-theme", NULL, NULL, cmd_change_theme},
    {"cp", "copy", "Copy-Item", cmd_cp},
    {"dhcp", "dhcpcd", NULL, cmd_dhcp},
    //{"doom", NULL, NULL, cmd_doom},
    {"flint", NULL, NULL, cmd_flint},
    {"find", NULL, NULL, cmd_find},
    {"grep", NULL, NULL, cmd_grep},
    {"kp", "panic", "kernel-panic", cmd_kp},
    {"chdrvlabel", NULL, NULL, cmd_chdrvlabel},
    {"larry", NULL, NULL, cmd_larry},
    {"loadkeys", NULL, NULL, cmd_loadkeys},
    {"mascot", NULL, NULL, cmd_mascot},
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
    {"shtdwn", "poweroff", "shutdown", cmd_shtdwn},
    {"tree", NULL, NULL, cmd_tree},
    {"chdrive", "cd-drive", NULL, cmd_chdrive},
};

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

static int command_prefix_matches(const char *candidate, const char *prefix)
{
    while (*prefix != '\0')
    {
        char left = *candidate++;
        char right = *prefix++;
        if (left >= 'A' && left <= 'Z') left = (char)(left - 'A' + 'a');
        if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');
        if (left != right)
        {
            return 0;
        }
    }
    return 1;
}

static void command_merge_match(const char *candidate, char *out,
                                unsigned int capacity, unsigned int *matches)
{
    unsigned int length = 0;
    while (candidate[length] != '\0') length++;
    if (*matches == 0)
    {
        unsigned int copy = length < capacity - 1 ? length : capacity - 1;
        memcpy(out, candidate, copy);
        out[copy] = '\0';
    }
    else
    {
        unsigned int common = 0;
        while (out[common] != '\0' && candidate[common] != '\0' &&
               out[common] == candidate[common])
        {
            common++;
        }
        out[common] = '\0';
    }
    (*matches)++;
}

unsigned int cmd_complete(const char *prefix, char *out, unsigned int capacity)
{
    unsigned int matches = 0;
    if (prefix == 0 || out == 0 || capacity == 0)
    {
        return 0;
    }
    out[0] = '\0';
    for (unsigned int i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    {
        const char *names[] = {commands[i].name, commands[i].alias, commands[i].alias2};
        for (unsigned int j = 0; j < sizeof(names) / sizeof(names[0]); j++)
        {
            if (names[j] != 0 && command_prefix_matches(names[j], prefix))
            {
                command_merge_match(names[j], out, capacity, &matches);
            }
        }
    }
    return matches;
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
