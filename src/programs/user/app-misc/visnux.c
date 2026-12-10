#include <lib/user_api.h>
#include <mydos.h>

static int visnux_strlen(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    (void)argc;
    (void)argv;

    /* The programs going to basically be like larry.c but instead of larry it's going to be Visnux
     * Also this is kind of my first time using micro
     */

    // Now for the messages, I'm just gonna copy them from larry.c
    typedef struct
    {
        const char *lines[3];
        unsigned int line_count;
    } larry_message_t;

    static const larry_message_t larry_message[] = {
        {{" < install visnux, larp better >", 0, 0}, 1},
    };

    unsigned int larry_message_count = sizeof(larry_message) / sizeof(larry_message[0]);
    const larry_message_t *message = &larry_message[api->run_count % larry_message_count];
    int border_width = 0;

    for (unsigned int i = 0; i < message->line_count; i++)
    {
        int line_width = visnux_strlen(message->lines[i]);
        if (line_width > border_width)
        {
            border_width = line_width;
        }
    }
    border_width += 2;
    if (border_width > api->screen_width)
    {
        border_width = api->screen_width;
    }
    border_width -= 3;

    char border[VGA_MAX_WIDTH + 1];
    border[0] = ' ';
    border[1] = ' ';
    for (int i = 2; i < border_width; i++)
    {
        border[i] = '_';
    }
    border[border_width] = '\0';

    api->println("v1sta_ loves Visnux (Linux)", WHITE);
    api->println("", WHITE);
    api->println(border, LIGHT_GREEN);

    for (unsigned int i = 0; i < message->line_count; i++)
    {
        api->println(message->lines[i], LIGHT_GREEN);
        // scrl(cursor_y);
    }
    for (int i = 2; i < border_width; i++)
    {
        border[i] = '-';
    }
    api->println(border, LIGHT_GREEN);

    // LITERALLY almostt all the code is copied from larry.c
    // Time to print the logo itself now

    api->println("        .zJJ1.", GREEN);
    api->println("      .UUUYYYYU..", GREEN);
    api->println("     :UUUYYYYYYY>.", GREEN);
    api->println("    .UUUYYYYYYYYU.", GREEN);
    api->println("    .]UYYYYYYYYUt\\zI.", GREEN);
    api->println("   .UUYYYYYYYYYYYYYYU.", GREEN);
    api->println("  'YYYUYYYYYYYYYYYYUU.", GREEN);
    api->println("  'YYYYYYYYYYYYYYYYYUU", GREEN);
    api->println("  ..UYYYYYYYYYYYYYYYYYY", GREEN);
    api->println("  !YYYYYYYYYYYYYYYYYYUf", GREEN);
    api->println("  XYYYYYYYYYYYYYYYYYUX.", GREEN);
    api->println("   'UYYUUU'pCXYYYYUX", GREEN);
    api->println("           dk", BROWN);
    api->println("           dp", BROWN);
    api->println("           bb", BROWN);
    api->println("           hd", BROWN);
    api->println("           ad", BROWN);
}
