#include <mydos.h>
#include "install_helpers.h"

void installer_main(const mydos_boot_module_t *modules, uint32_t module_count)
{
    fs_configure_volume_mapping();
    clear_screen();

    int cursor_y = 0;
    println("Welcome to MyDOS v0.8!", LIGHT_GREY, 0, &cursor_y);
    println("Remember to follow the installation guide at: https://avianca17.github.io/", LIGHT_GREY, 0, &cursor_y);

    char cmd[VGA_MAX_WIDTH - PROMPT_LENGTH + 1];
    int cmd_len = 0;
    int cursor_x = 2;

    print("#", WHITE, 0, cursor_y);
    move_cursor(cursor_x, cursor_y);

    for (;;)
    {
        int key = keyboard_getchar();
        if (key == 0)
        {
            continue;
        }

        if (key == '\b')
        {
            if (cmd_len > 0)
            {
                cmd_len--;
                cmd[cmd_len] = '\0';
                cursor_x--;
                print(" ", WHITE, cursor_x, cursor_y);
                move_cursor(cursor_x, cursor_y);
            }
        }
        else if (key == '\n' || key == '\r')
        {
            cmd[cmd_len] = '\0';
            scrl(&cursor_y);

            if (strcmp(cmd, "clear") == 0 || strcmp(cmd, "cls") == 0)
            {
                clear_screen();
                cursor_y = 0;
            }
            else
            {
                run_installer_command(cmd, modules, module_count, &cursor_y);
            }

            cmd_len = 0;
            cursor_x = 2;
            print("#", WHITE, 0, cursor_y);
            move_cursor(cursor_x, cursor_y);
        }
        else if (key >= ' ' && key <= '~' &&
                 cmd_len < (int)sizeof(cmd) - 1 &&
                 cursor_x < vga_screen_width())
        {
            cmd[cmd_len++] = key;
            cmd[cmd_len] = '\0';
            char character[2] = {key, '\0'};
            print(character, WHITE, cursor_x, cursor_y);
            cursor_x++;
            move_cursor(cursor_x, cursor_y);
        }
    }
}
