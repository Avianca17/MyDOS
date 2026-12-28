#include <mydos.h>
#include <lib/user_api.h>
#include "myeditor_helpers.h"

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->version < 6 || api->getchar == 0 ||
        api->print == 0 ||
        api->screen_width < 40 || api->screen_width > EDITOR_MAX_WIDTH ||
        api->screen_height < 12 ||
        api->screen_height > EDITOR_MAX_HEIGHT)
    {
        return 1;
    }

    editor_api = api;
    for (int row = 0; row < EDITOR_MAX_ROWS; row++)
    {
        line_lengths[row] = 0;
    }
    line_count = 1;
    current_filename[0] = '\0';
    has_filename = 0;
    has_unsaved_changes = 0;
    current_syntax = SYNTAX_REGULAR;
    cursor_x = 0;
    cursor_y = 0;

    editor_ui();
    if (argc > 1)
    {
        editor_load_status status = load_document(argv[1]);
        if (status == EDITOR_LOAD_OK)
        {
            show_status("Opened file.", GREEN);
        }
        else if (status == EDITOR_LOAD_TOO_LARGE)
        {
            show_status("Open failed: document too large.", RED);
        }
        else if (status == EDITOR_LOAD_INVALID_TEXT)
        {
            show_status("Open failed: unsupported text.", RED);
        }
        else
        {
            show_status("Open failed: file error.", RED);
        }
    }
    draw_document();

    for (;;)
    {
        int key = api->getchar();
        if (key == KEY_F3)
        {
            if (!has_unsaved_changes || confirm("Discard unsaved changes? (y/n)")) 
            {
                break;
            }
            show_status("Exit cancelled.", YELLOW);
        }
        else if (key == 0)
        {
            continue;
        }
        else if (key == KEY_F1)
        {
            save_file();
        }
        else if (key == KEY_F2)
        {
            if (open_file())
            {
                cursor_x = 0;
                cursor_y = 0;
            }
        }
        else if (key == KEY_ARROW_UP)
        {
            if (cursor_y > 0)
            {
                cursor_y--;
                if (cursor_x > line_lengths[cursor_y])
                {
                    cursor_x = line_lengths[cursor_y];
                }
            }
        }
        else if (key == KEY_ARROW_DOWN)
        {
            if (cursor_y + 1 < line_count)
            {
                cursor_y++;
                if (cursor_x > line_lengths[cursor_y])
                {
                    cursor_x = line_lengths[cursor_y];
                }
            }
        }
        else if (key == KEY_ARROW_LEFT)
        {
            if (cursor_x > 0)
            {
                cursor_x--;
            }
            else if (cursor_y > 0)
            {
                cursor_y--;
                cursor_x = line_lengths[cursor_y];
            }
        }
        else if (key == KEY_ARROW_RIGHT)
        {
            if (cursor_x < line_lengths[cursor_y])
            {
                cursor_x++;
            }
            else if (cursor_y + 1 < line_count)
            {
                cursor_y++;
                cursor_x = 0;
            }
        }
        else if (key == '\b')
        {
            if (cursor_x > 0)
            {
                cursor_x--;
                delete_character(cursor_y, cursor_x);
                has_unsaved_changes = 1;
            }
            else if (cursor_y > 0 && join_with_previous_line(cursor_y))
            {
                cursor_y--;
                cursor_x = line_lengths[cursor_y];
                has_unsaved_changes = 1;
            }
        }
        else if (key == '\n' || key == '\r')
        {
            if (split_line(cursor_y, cursor_x))
            {
                cursor_y++;
                cursor_x = 0;
                has_unsaved_changes = 1;
            }
        }
        else if (key >= 32 && key <= 126 &&
                 line_lengths[cursor_y] < editor_columns())
        {
            insert_character(cursor_y, cursor_x, (char)key);
            cursor_x++;
            has_unsaved_changes = 1;
        }

        draw_document();
    }

    editor_clear();
    return 0;
}
