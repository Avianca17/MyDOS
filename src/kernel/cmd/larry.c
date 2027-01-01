#include <cmd/cmd.h>

typedef struct
{
    const char *lines[3];
    unsigned int line_count;
} larry_message_t;

static const larry_message_t larry_messages[] = {
    {{" < Live, Love, Compile! >", 0, 0}, 1},
    {{" < Have you mooed today? >", 0, 0}, 1},
    {{" < tree  - v1sta_ >", 0, 0}, 1},
    {{" < There is a pipe bomb at your door >",
      " <           - Pitbull               >"},
     2},
    {{" < Install Gentoo Linux on your PC today! >", 0, 0}, 1},
    {{" < I wish I could get a free bag of chips... >", 0, 0}, 1},
    {{" < its for my kernel >",
      " <    - mayainit     >"},
     2},
    {{" < doas emerge --ask --verbose --update --deep --newuse @world >", 0, 0}, 1}
};

void cmd_larry(char *args, int *cursor_y)
{
    static unsigned int larry_message_index;
    const larry_message_t *message = &larry_messages[larry_message_index];
    int border_width = 0;

    (void)args;

    for (unsigned int i = 0; i < message->line_count; i++)
    {
        int line_width = strlen(message->lines[i]);
        if (line_width > border_width)
        {
            border_width = line_width;
        }
    }
    border_width += 2;
    if (border_width > vga_screen_width())
    {
        border_width = vga_screen_width();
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

    println("Larry loves Gentoo (Linux)", WHITE, 0, cursor_y);
    scrl(cursor_y);
    println(border, LIGHT_GREY, 0, cursor_y);
    for (unsigned int i = 0; i < message->line_count; i++)
    {
        println(message->lines[i], LIGHT_GREY, 0, cursor_y);
    }
    for (int i = 2; i < border_width; i++)
    {
        border[i] = '-';
    }
    println(border, LIGHT_GREY, 0, cursor_y);
    println("        \\   ^__^", LIGHT_GREY, 0, cursor_y);
    println("         \\  (oo)\\_______", LIGHT_GREY, 0, cursor_y);
    println("            (__)\\        )\\/\\", LIGHT_GREY, 0, cursor_y);
    println("                ||----w |", LIGHT_GREY, 0, cursor_y);
    println("                ||     ||", LIGHT_GREY, 0, cursor_y);
    scrl(cursor_y);

    larry_message_index =
        (larry_message_index + 1) %
        (sizeof(larry_messages) / sizeof(larry_messages[0]));
}
