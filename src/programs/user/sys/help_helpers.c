#include "help_helpers.h"

static const mydos_user_api_t *help_api;

static const char *const help_commands[] =
    {
        "date", "echo", "set", "sleep", "uptime", "clear", "shlogo",
        "rbt", "shtdwn", "kp", "beep", "help", "change-theme",
        "loadkeys", "dhcp", "ping", "flint", "fetch", "mkfile", "cp",
        "mv", "ls", "tree", "lsdrv", "mkdir", "rm", "cd", "read",
        "pwd", "mkfat", "mk-mbr-part", "larry"};

static const struct
{
    const char *typo;
    const char *command;
} help_typos[] =
    {
        {"up", "uptime"},
        {"flinr", "flint"},
        {"echi", "echo"},
        {"mkfau", "mkfat"},
        {"sl", "ls"},
        {"change.theme", "change-theme"}};

void help_helpers_init(const mydos_user_api_t *api)
{
    help_api = api;
}

void help_helpers_print(const char *text, unsigned char color, int x, int y)
{
    help_api->print(text, color, x, y);
}

void help_helpers_println(const char *text, unsigned char color, int x, int *cursor_y)
{
    help_helpers_print(text, color, x, *cursor_y);
    help_helpers_scroll(cursor_y);
}

void help_helpers_scroll(int *cursor_y)
{
    help_api->scroll(cursor_y);
}

int help_equal(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right)
    {
        left++;
        right++;
    }
    return *left == *right;
}

int help_is_command(const char *command)
{
    unsigned int i;

    for (i = 0; i < sizeof(help_commands) / sizeof(help_commands[0]); i++)
    {
        if (help_equal(command, help_commands[i]))
        {
            return 1;
        }
    }
    return 0;
}

static const char *help_suggestion(const char *typo)
{
    unsigned int i;

    for (i = 0; i < sizeof(help_typos) / sizeof(help_typos[0]); i++)
    {
        if (help_equal(typo, help_typos[i].typo))
        {
            return help_typos[i].command;
        }
    }
    return 0;
}

static unsigned int help_text_length(const char *text)
{
    unsigned int length = 0;

    while (*text != '\0')
    {
        length++;
        text++;
    }
    return length;
}

void help_row(const char *text, unsigned char color, int *cursor_y)
{
    help_helpers_println(text, color, 2, cursor_y);
}

void help_section(const char *title, int *cursor_y)
{
    help_helpers_println(title, WHITE, 0, cursor_y);
}

void help_command_header(const char *command, int *cursor_y)
{
    help_section("NAME", cursor_y);
    help_helpers_print(command, LIGHT_GREY, 0, *cursor_y);
    help_helpers_println("", LIGHT_GREY, 20, cursor_y);
    help_helpers_print(command, LIGHT_GREY, 2, *cursor_y);
    help_section("SYNOPSIS", cursor_y);
}

void help_usage(const char *synopsis, int *cursor_y)
{
    help_helpers_println(synopsis, LIGHT_GREY, 2, cursor_y);
    help_section("DESCRIPTION", cursor_y);
}

void help_description(const char *text, int *cursor_y)
{
    help_helpers_println(text, LIGHT_GREY, 2, cursor_y);
}

void help_example(const char *example, int *cursor_y)
{
    help_section("EXAMPLE", cursor_y);
    help_description(example, cursor_y);
}

void help_unknown_command(const char *command, int *cursor_y)
{
    const char *suggestion = help_suggestion(command);

    if (suggestion == 0)
    {
        help_helpers_println("trml: help: not a valid command.", LIGHT_GREY, 0, cursor_y);
        return;
    }

    help_helpers_print("trml: help: not a valid command. did you mean 'help ",
                       LIGHT_GREY, 0, *cursor_y);
    help_helpers_print(suggestion, LIGHT_GREY, 52, *cursor_y);
    help_helpers_print("'?", LIGHT_GREY, 52 + help_text_length(suggestion),
                       *cursor_y);
    help_helpers_scroll(cursor_y);
}
