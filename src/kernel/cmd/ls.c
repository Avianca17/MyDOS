#include <cmd/cmd.h>

#define LS_MAX_ENTRIES 256u
#define LS_NAME_CAPACITY 258u

typedef struct
{
    char name[LS_NAME_CAPACITY];
    int is_directory;
} ls_entry_t;

static ls_entry_t ls_entries[LS_MAX_ENTRIES];

static void ls_add_entry(const FILINFO *file_info, unsigned int *count,
                         int *overflow)
{
    if (*count >= LS_MAX_ENTRIES)
    {
        *overflow = 1;
        return;
    }

    ls_entry_t *entry = &ls_entries[(*count)++];
    unsigned int i = 0;
    while (file_info->fname[i] != '\0' && i + 2 < LS_NAME_CAPACITY)
    {
        entry->name[i] = file_info->fname[i];
        i++;
    }
    entry->name[i] = '\0';
    entry->is_directory = (file_info->fattrib & AM_DIR) != 0;
}

static void ls_sort_entries(unsigned int count)
{
    for (unsigned int i = 1; i < count; i++)
    {
        ls_entry_t entry = ls_entries[i];
        unsigned int position = i;
        while (position > 0 && strcmp(ls_entries[position - 1].name, entry.name) > 0)
        {
            ls_entries[position] = ls_entries[position - 1];
            position--;
        }
        ls_entries[position] = entry;
    }
}

static void ls_print_entries(unsigned int count, int *cursor_y)
{
    if (count == 0)
    {
        return;
    }

    int screen_width = vga_screen_width();
    if (screen_width <= 0 || screen_width > VGA_MAX_WIDTH)
    {
        screen_width = VGA_MAX_WIDTH;
    }

    unsigned int longest = 0;
    for (unsigned int i = 0; i < count; i++)
    {
        unsigned int length = (unsigned int)strlen(ls_entries[i].name) +
                              (ls_entries[i].is_directory ? 1u : 0u);
        if (length > longest)
        {
            longest = length;
        }
    }

    if (longest > (unsigned int)screen_width)
    {
        longest = (unsigned int)screen_width;
    }
    unsigned int cell_width = longest + 2u;
    unsigned int columns = (unsigned int)screen_width / cell_width;
    if (columns == 0)
    {
        columns = 1;
        cell_width = (unsigned int)screen_width;
    }
    unsigned int rows = (count + columns - 1u) / columns;

    for (unsigned int row = 0; row < rows; row++)
    {
        for (unsigned int column = 0; column < columns; column++)
        {
            unsigned int index = column * rows + row;
            if (index >= count)
            {
                continue;
            }

            char display[VGA_MAX_WIDTH + 1];
            unsigned int length = (unsigned int)strlen(ls_entries[index].name);
            unsigned int display_length = length;
            if (display_length + (ls_entries[index].is_directory ? 1u : 0u) > cell_width)
            {
                display_length = cell_width > 0 ? cell_width - 1u : 0;
            }
            memcpy(display, ls_entries[index].name, display_length);
            if (display_length < length)
            {
                display[display_length++] = '~';
            }
            else if (ls_entries[index].is_directory && display_length < cell_width)
            {
                display[display_length++] = '/';
            }
            display[display_length] = '\0';

            unsigned int x = column * cell_width;
            print(display, ls_entries[index].is_directory ? LIGHT_BLUE : WHITE,
                  (int)x, *cursor_y);
        }
        scrl(cursor_y);
    }
}

void cmd_ls(char *args, int *cursor_y)
{
    while (*args == ' ')
    {
        args++;
    }

    unsigned int count = 0;
    int overflow = 0;
    FRESULT result;

    if (strcmp(args, "*.txt") == 0)
    {
        DIR directory;
        FILINFO file_info;
        result = f_findfirst(&directory, &file_info, ".", "*.txt");
        while (result == FR_OK && file_info.fname[0] != '\0')
        {
            ls_add_entry(&file_info, &count, &overflow);
            if (overflow)
            {
                break;
            }
            result = f_findnext(&directory, &file_info);
        }
        f_closedir(&directory);
    }
    else
    {
        const char *list_path = args[0] == '\0' ? "." : args;
        DIR directory;
        FILINFO file_info;
        result = f_opendir(&directory, list_path);
        if (result == FR_OK)
        {
            for (;;)
            {
                result = f_readdir(&directory, &file_info);
                if (result != FR_OK || file_info.fname[0] == '\0')
                {
                    break;
                }
                ls_add_entry(&file_info, &count, &overflow);
                if (overflow)
                {
                    break;
                }
            }
            f_closedir(&directory);
        }
    }

    ls_sort_entries(count);
    ls_print_entries(count, cursor_y);

    if (result != FR_OK)
    {
        println("ls: Could not list files.", RED, 0, cursor_y);
    }
    if (overflow)
    {
        println("ls: showing first 256 entries.", YELLOW, 0, cursor_y);
    }
}
