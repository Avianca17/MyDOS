#include <lib/user_api.h>

#define EDITOR_START_X 1
#define EDITOR_START_Y 3
#define EDITOR_MAX_ROWS 56
#define EDITOR_MAX_COLUMNS 158
#define EDITOR_FILENAME_MAX 32
#define EDITOR_STATUS_X 36
#define EDITOR_STATUS_Y 1
#define EDITOR_MAX_WIDTH 160
#define EDITOR_MAX_HEIGHT 60

typedef enum
{
    EDITOR_LOAD_OK,
    EDITOR_LOAD_TOO_LARGE,
    EDITOR_LOAD_INVALID_TEXT,
    EDITOR_LOAD_IO_ERROR
} editor_load_status;

static const mydos_user_api_t *editor_api;
static char document[EDITOR_MAX_ROWS][EDITOR_MAX_COLUMNS];
static int line_lengths[EDITOR_MAX_ROWS];
static char load_buffer[EDITOR_MAX_ROWS][EDITOR_MAX_COLUMNS];
static int load_line_lengths[EDITOR_MAX_ROWS];
static int line_count;
static int cursor_x;
static int cursor_y;
static char current_filename[EDITOR_FILENAME_MAX + 1];
static int has_filename;
static int has_unsaved_changes;

static int editor_rows(void)
{
    return editor_api->screen_height - EDITOR_START_Y - 1;
}

static int editor_columns(void)
{
    return editor_api->screen_width - 2;
}

static int editor_strlen(const char *text)
{
    int length = 0;
    while (text[length] != '\0')
    {
        length++;
    }
    return length;
}

static void editor_move_cursor(int x, int y)
{
    if (editor_api->version >= 7 && editor_api->move_cursor != 0)
    {
        editor_api->move_cursor(x, y);
    }
    else
    {
        editor_api->print("|", 0x0E, x, y);
    }
}

static void editor_clear(void)
{
    char blank[EDITOR_MAX_WIDTH + 1];
    for (int x = 0; x < editor_api->screen_width; x++)
    {
        blank[x] = ' ';
    }
    blank[editor_api->screen_width] = '\0';
    for (int y = 0; y < editor_api->screen_height; y++)
    {
        editor_api->print(blank, 0x07, 0, y);
    }
}

static void show_status(const char *message, uint8_t color)
{
    int width = editor_api->screen_width - EDITOR_STATUS_X - 1;
    if (width <= 0)
    {
        return;
    }
    char blank[EDITOR_MAX_WIDTH + 1];
    for (int i = 0; i < width; i++)
    {
        blank[i] = ' ';
    }
    blank[width] = '\0';
    editor_api->print(blank, 0x07, EDITOR_STATUS_X, EDITOR_STATUS_Y);
    editor_api->print(message, color, EDITOR_STATUS_X, EDITOR_STATUS_Y);
}

static int read_filename(char *filename, const char *prompt)
{
    int length = 0;
    int prompt_length = editor_strlen(prompt);
    int max_length = editor_api->screen_width - EDITOR_STATUS_X -
                     prompt_length - 1;
    if (max_length > EDITOR_FILENAME_MAX)
    {
        max_length = EDITOR_FILENAME_MAX;
    }
    if (max_length <= 0)
    {
        return 0;
    }

    filename[0] = '\0';
    show_status(prompt, 0x0F);
    editor_move_cursor(EDITOR_STATUS_X + prompt_length, EDITOR_STATUS_Y);
    for (;;)
    {
        int key = editor_api->getchar();
        if (key == 0)
        {
            continue;
        }
        if (key == 0x1B)
        {
            return 0;
        }
        if (key == '\n' || key == '\r')
        {
            filename[length] = '\0';
            return length > 0;
        }
        if (key == '\b')
        {
            if (length > 0)
            {
                length--;
                filename[length] = '\0';
                editor_api->print(" ", 0x0F,
                                  EDITOR_STATUS_X + prompt_length + length,
                                  EDITOR_STATUS_Y);
                editor_move_cursor(
                    EDITOR_STATUS_X + prompt_length + length,
                    EDITOR_STATUS_Y);
            }
        }
        else if (key >= 32 && key <= 126 && length < max_length)
        {
            filename[length++] = (char)key;
            filename[length] = '\0';
            char glyph[2] = {(char)key, '\0'};
            editor_api->print(glyph, 0x0F,
                              EDITOR_STATUS_X + prompt_length + length - 1,
                              EDITOR_STATUS_Y);
            editor_move_cursor(
                EDITOR_STATUS_X + prompt_length + length, EDITOR_STATUS_Y);
        }
    }
}

static int confirm(const char *message)
{
    show_status(message, 0x0E);
    for (;;)
    {
        int key = editor_api->getchar();
        if (key == 0)
        {
            continue;
        }
        if (key == 'y' || key == 'Y')
        {
            return 1;
        }
        if (key == 'n' || key == 'N' || key == 0x1B)
        {
            return 0;
        }
    }
}

static int save_document(const char *filename)
{
    static const char newline[] = "\r\n";
    if (editor_api->file_open == 0 || editor_api->file_write == 0 ||
        editor_api->file_close == 0)
    {
        return 0;
    }
    void *file = editor_api->file_open(
        filename, MYDOS_FILE_CREATE | MYDOS_FILE_WRITE | MYDOS_FILE_TRUNCATE);
    if (file == 0)
    {
        return 0;
    }

    int ok = 1;
    for (int row = 0; row < line_count; row++)
    {
        if (line_lengths[row] > 0 &&
            editor_api->file_write(file, document[row],
                                  (uint32_t)line_lengths[row]) !=
                line_lengths[row])
        {
            ok = 0;
            break;
        }
        if (row + 1 < line_count &&
            editor_api->file_write(file, newline, sizeof(newline) - 1) !=
                sizeof(newline) - 1)
        {
            ok = 0;
            break;
        }
    }
    if (editor_api->file_close(file) != 0)
    {
        ok = 0;
    }
    return ok;
}

static void save_file(void)
{
    char filename[EDITOR_FILENAME_MAX + 1];
    if (has_filename)
    {
        int i = 0;
        while (current_filename[i] != '\0')
        {
            filename[i] = current_filename[i];
            i++;
        }
        filename[i] = '\0';
    }
    else
    {
        if (!read_filename(filename, "Save as: "))
        {
            show_status("Save cancelled.", 0x0E);
            return;
        }
        if (editor_api->file_open != 0)
        {
            void *existing = editor_api->file_open(filename, MYDOS_FILE_READ);
            if (existing != 0)
            {
                editor_api->file_close(existing);
                if (!confirm("File exists. Overwrite? (y/n)"))
                {
                    show_status("Save cancelled.", 0x0E);
                    return;
                }
            }
        }
    }

    if (!save_document(filename))
    {
        show_status("Save failed: file error.", 0x04);
        return;
    }

    int i = 0;
    while (filename[i] != '\0' && i < EDITOR_FILENAME_MAX)
    {
        current_filename[i] = filename[i];
        i++;
    }
    current_filename[i] = '\0';
    has_filename = 1;
    has_unsaved_changes = 0;

    char message[EDITOR_FILENAME_MAX + 8];
    const char prefix[] = "Saved: ";
    int position = 0;
    while (prefix[position] != '\0')
    {
        message[position] = prefix[position];
        position++;
    }
    for (int j = 0; filename[j] != '\0' && position < (int)sizeof(message) - 1;
         j++)
    {
        message[position++] = filename[j];
    }
    message[position] = '\0';
    show_status(message, 0x02);
}

static editor_load_status load_document(const char *filename)
{
    if (editor_strlen(filename) > EDITOR_FILENAME_MAX)
    {
        return EDITOR_LOAD_IO_ERROR;
    }
    if (editor_api->file_open == 0 || editor_api->file_read == 0 ||
        editor_api->file_close == 0)
    {
        return EDITOR_LOAD_IO_ERROR;
    }

    for (int y = 0; y < EDITOR_MAX_ROWS; y++)
    {
        load_line_lengths[y] = 0;
        for (int x = 0; x < EDITOR_MAX_COLUMNS; x++)
        {
            load_buffer[y][x] = '\0';
        }
    }

    void *file = editor_api->file_open(filename, MYDOS_FILE_READ);
    if (file == 0)
    {
        return EDITOR_LOAD_IO_ERROR;
    }

    int row = 0;
    int column = 0;
    int loaded_line_count = 1;
    int pending_newline = 0;
    editor_load_status status = EDITOR_LOAD_OK;
    unsigned char buffer[128];

    for (;;)
    {
        int32_t bytes_read =
            editor_api->file_read(file, buffer, sizeof(buffer));
        if (bytes_read < 0)
        {
            status = EDITOR_LOAD_IO_ERROR;
            break;
        }
        if (bytes_read == 0)
        {
            break;
        }

        for (int i = 0; i < bytes_read; i++)
        {
            unsigned char character = buffer[i];
            if (character == '\r')
            {
                continue;
            }
            if (character == '\n')
            {
                if (pending_newline)
                {
                    if (row + 1 >= editor_rows())
                    {
                        status = EDITOR_LOAD_TOO_LARGE;
                        break;
                    }
                    row++;
                    column = 0;
                    loaded_line_count = row + 1;
                }
                pending_newline = 1;
                continue;
            }

            if (character < 32 || character > 126)
            {
                status = EDITOR_LOAD_INVALID_TEXT;
                break;
            }
            if (pending_newline)
            {
                if (row + 1 >= editor_rows())
                {
                    status = EDITOR_LOAD_TOO_LARGE;
                    break;
                }
                row++;
                column = 0;
                loaded_line_count = row + 1;
                pending_newline = 0;
            }
            if (column >= editor_columns())
            {
                status = EDITOR_LOAD_TOO_LARGE;
                break;
            }
            load_buffer[row][column++] = (char)character;
            load_line_lengths[row] = column;
        }
        if (status != EDITOR_LOAD_OK)
        {
            break;
        }
    }

    if (editor_api->file_close(file) != 0 && status == EDITOR_LOAD_OK)
    {
        status = EDITOR_LOAD_IO_ERROR;
    }
    if (status != EDITOR_LOAD_OK)
    {
        return status;
    }

    for (int y = 0; y < EDITOR_MAX_ROWS; y++)
    {
        line_lengths[y] = load_line_lengths[y];
        for (int x = 0; x < EDITOR_MAX_COLUMNS; x++)
        {
            document[y][x] = load_buffer[y][x];
        }
    }
    line_count = loaded_line_count;
    for (int i = 0; i < EDITOR_FILENAME_MAX; i++)
    {
        current_filename[i] = filename[i];
        if (filename[i] == '\0')
        {
            break;
        }
    }
    current_filename[EDITOR_FILENAME_MAX] = '\0';
    has_filename = 1;
    has_unsaved_changes = 0;
    cursor_x = 0;
    cursor_y = 0;
    return EDITOR_LOAD_OK;
}

static int open_file(void)
{
    char filename[EDITOR_FILENAME_MAX + 1];
    if (has_unsaved_changes && !confirm("Discard unsaved changes? (y/n)"))
    {
        show_status("Open cancelled; changes kept.", 0x0E);
        return 0;
    }
    if (!read_filename(filename, "Open: "))
    {
        show_status("Open cancelled.", 0x0E);
        return 0;
    }

    editor_load_status status = load_document(filename);
    if (status == EDITOR_LOAD_TOO_LARGE)
    {
        show_status("Open failed: document too large.", 0x04);
        return 0;
    }
    if (status == EDITOR_LOAD_INVALID_TEXT)
    {
        show_status("Open failed: unsupported text.", 0x04);
        return 0;
    }
    if (status == EDITOR_LOAD_IO_ERROR)
    {
        show_status("Open failed: file error.", 0x04);
        return 0;
    }

    char message[EDITOR_FILENAME_MAX + 9];
    const char prefix[] = "Opened: ";
    int position = 0;
    while (prefix[position] != '\0')
    {
        message[position] = prefix[position];
        position++;
    }
    for (int i = 0; filename[i] != '\0'; i++)
    {
        message[position++] = filename[i];
    }
    message[position] = '\0';
    show_status(message, 0x02);
    return 1;
}

static void draw_document(void)
{
    char display_line[EDITOR_MAX_COLUMNS + 1];
    int rows = editor_rows();
    int columns = editor_columns();
    for (int row = 0; row < rows; row++)
    {
        for (int column = 0; column < columns; column++)
        {
            display_line[column] =
                column < line_lengths[row] ? document[row][column] : ' ';
        }
        display_line[columns] = '\0';
        editor_api->print(display_line, 0x0F, EDITOR_START_X,
                          EDITOR_START_Y + row);
    }

    int display_x = EDITOR_START_X + cursor_x;
    if (display_x > EDITOR_START_X + columns - 1)
    {
        display_x = EDITOR_START_X + columns - 1;
    }
    editor_move_cursor(display_x, EDITOR_START_Y + cursor_y);
}

static void insert_character(int row, int column, char character)
{
    if (line_lengths[row] >= editor_columns())
    {
        return;
    }
    for (int x = line_lengths[row]; x > column; x--)
    {
        document[row][x] = document[row][x - 1];
    }
    document[row][column] = character;
    line_lengths[row]++;
}

static void delete_character(int row, int column)
{
    for (int x = column; x < line_lengths[row] - 1; x++)
    {
        document[row][x] = document[row][x + 1];
    }
    line_lengths[row]--;
}

static int split_line(int row, int column)
{
    if (line_count >= editor_rows())
    {
        return 0;
    }
    for (int y = line_count; y > row + 1; y--)
    {
        line_lengths[y] = line_lengths[y - 1];
        for (int x = 0; x < line_lengths[y]; x++)
        {
            document[y][x] = document[y - 1][x];
        }
    }
    int next_length = line_lengths[row] - column;
    for (int x = 0; x < next_length; x++)
    {
        document[row + 1][x] = document[row][column + x];
    }
    line_lengths[row + 1] = next_length;
    line_lengths[row] = column;
    line_count++;
    return 1;
}

static int join_with_previous_line(int row)
{
    int previous_length = line_lengths[row - 1];
    if (previous_length + line_lengths[row] > editor_columns())
    {
        return 0;
    }
    for (int x = 0; x < line_lengths[row]; x++)
    {
        document[row - 1][previous_length + x] = document[row][x];
    }
    line_lengths[row - 1] += line_lengths[row];
    for (int y = row; y < line_count - 1; y++)
    {
        line_lengths[y] = line_lengths[y + 1];
        for (int x = 0; x < line_lengths[y]; x++)
        {
            document[y][x] = document[y + 1][x];
        }
    }
    line_count--;
    line_lengths[line_count] = 0;
    return 1;
}

static void editor_ui(void)
{
    editor_clear();
    int width = editor_api->screen_width;
    int height = editor_api->screen_height;
    for (int y = 0; y < height; y++)
    {
        editor_api->print("|", 0x07, 0, y);
        editor_api->print("|", 0x07, width - 1, y);
    }
    char border[EDITOR_MAX_WIDTH + 1];
    for (int x = 0; x < width; x++)
    {
        border[x] = '=';
    }
    border[width] = '\0';
    editor_api->print(border, 0x07, 0, 0);
    editor_api->print(border, 0x07, 0, height - 1);
    editor_api->print("MYEDITOR", 0x02, 2, 0);
    editor_api->print("F1", 0x07, 2, 1);
    editor_api->print("Save", 0x07, 5, 1);
    editor_api->print("F2", 0x07, 15, 1);
    editor_api->print("Open", 0x07, 18, 1);
    editor_api->print("F3", 0x07, 28, 1);
    editor_api->print("Exit", 0x07, 31, 1);
    for (int x = 0; x < width; x++)
    {
        editor_api->print("-", 0x07, x, 2);
    }
}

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
    cursor_x = 0;
    cursor_y = 0;

    editor_ui();
    if (argc > 1)
    {
        editor_load_status status = load_document(argv[1]);
        if (status == EDITOR_LOAD_OK)
        {
            show_status("Opened file.", 0x02);
        }
        else if (status == EDITOR_LOAD_TOO_LARGE)
        {
            show_status("Open failed: document too large.", 0x04);
        }
        else if (status == EDITOR_LOAD_INVALID_TEXT)
        {
            show_status("Open failed: unsupported text.", 0x04);
        }
        else
        {
            show_status("Open failed: file error.", 0x04);
        }
    }
    draw_document();

    for (;;)
    {
        int key = api->getchar();
        if (key == 0xC9)
        {
            break;
        }
        if (key == 0)
        {
            continue;
        }
        if (key == 0xCD)
        {
            save_file();
        }
        else if (key == 0xBA)
        {
            if (open_file())
            {
                cursor_x = 0;
                cursor_y = 0;
            }
        }
        else if (key == 0xF0)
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
        else if (key == 0xF1)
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
        else if (key == 0xF2)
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
        else if (key == 0xF3)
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
