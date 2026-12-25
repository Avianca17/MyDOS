#include <lib/user_api.h>
#include <mydos.h>
#include "string_helpers.h"

static uint8_t echo_parse_color(const char *name)
{
    if (equal(name, "black")) return BLACK;
    if (equal(name, "red")) return RED;
    if (equal(name, "green")) return GREEN;
    if (equal(name, "blue")) return BLUE;
    if (equal(name, "cyan")) return CYAN;
    if (equal(name, "magenta")) return MAGENTA;
    if (equal(name, "brown")) return BROWN;
    if (equal(name, "light_grey")) return LIGHT_GREY;
    if (equal(name, "dark_grey")) return DARK_GREY;
    if (equal(name, "light_blue")) return LIGHT_BLUE;
    if (equal(name, "light_green")) return LIGHT_GREEN;
    if (equal(name, "light_cyan")) return LIGHT_CYAN;
    if (equal(name, "light_red")) return LIGHT_RED;
    if (equal(name, "light_magenta")) return LIGHT_MAGENTA;
    if (equal(name, "yellow")) return YELLOW;
    if (equal(name, "white")) return WHITE;
    return 0xFFu;
}

static int echo_prefix(const char *text, const char *prefix)
{
    while (*prefix != 0)
    {
        if (*text++ != *prefix++) return 0;
    }
    return 1;
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->println == 0)
    {
        return 1;
    }
    if (argc < 2)
    {
        api->println("echo: echo requires some text", RED);
        return 0;
    }

    uint8_t color = WHITE;
    int first_text = 1;
    const char *color_name = 0;
    if (equal(argv[1], "-c") || equal(argv[1], "--color"))
    {
        if (argc < 4)
        {
            api->println("echo: echo requires a color and some text", RED);
            return 0;
        }
        color_name = argv[2];
        first_text = 3;
    }
    else if (echo_prefix(argv[1], "-c:") || echo_prefix(argv[1], "--color:"))
    {
        color_name = argv[1] + (argv[1][2] == 58 ? 3 : 8);
        first_text = 2;
        if (color_name[0] == 0 || argc < 3)
        {
            api->println("echo: echo requires a color and some text", RED);
            return 0;
        }
    }

    if (color_name != 0)
    {
        color = echo_parse_color(color_name);
        if (color == 0xFFu)
        {
            api->println("echo: unknown color, defaulting to default color.", RED);
            color = WHITE;
        }
    }

    char text[256];
    uint32_t length = 0;
    for (int i = first_text; i < argc; i++)
    {
        if (i != first_text)
        {
            if (length + 1 >= sizeof(text))
            {
                api->println("echo: text is too long", RED);
                return 0;
            }
            text[length++] = 32;
        }
        for (const char *part = argv[i]; *part != 0; part++)
        {
            if (length + 1 >= sizeof(text))
            {
                api->println("echo: text is too long", RED);
                return 0;
            }
            text[length++] = *part;
        }
    }
    text[length] = 0;
    api->println(text, color);
    return 0;
}
