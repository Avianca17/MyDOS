#include <cmd/cmd.h>

#define MASCOT_WIDTH 16
#define MASCOT_HEIGHT 10

void cmd_mascot(char *args, int *cursor_y)
{
    if (args[0] != '\0')
    {
        println("Usage: mascot", RED, 0, cursor_y);
        return;
    }

    while (*cursor_y + MASCOT_HEIGHT >= vga_screen_height())
    {
        int scroll_y = vga_screen_height();
        scroll_screen(&scroll_y);
        (*cursor_y)--;
    }

    static const char *const mascot[] = {
        "       X",
        "      /",
        "      |",
        "   -----------",
        " #-------------#",
        "  |           |",
        "  |   >    <  |",
        "  |           |",
        "  |           |",
        "  |/\\/\\/\\/\\/\\/|"};
    static const unsigned char propeller_colors[] = {
        BLUE, BLUE, BLUE, BLUE, YELLOW, YELLOW,
        YELLOW, YELLOW, RED, RED, RED};

    int x = (vga_screen_width() - MASCOT_WIDTH) / 2;
    int y = *cursor_y;
    if (x < 0)
    {
        x = 0;
    }

    for (unsigned int row = 0; row < MASCOT_HEIGHT; row++)
    {
        print(mascot[row], WHITE, x, y + (int)row);
    }

    /* Give the propeller and hat band distinct solid-color sections. */
    for (unsigned int i = 0; i < 11; i++)
    {
        print("-", propeller_colors[i],
              x + 3 + (int)i, y + 3);
    }
    print("#", WHITE, x + 1, y + 4);
    print("#", WHITE, x + 15, y + 4);
    for (unsigned int i = 0; i < 13; i++)
    {
        print("-", GREEN,
              x + 2 + (int)i, y + 4);
    }

    *cursor_y = y + MASCOT_HEIGHT - 1;
    scrl(cursor_y);
}
