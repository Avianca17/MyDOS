#include "myeditor_helpers.h"

const mydos_user_api_t *editor_api;
int *line_lengths;
int line_count;
int cursor_x;
int cursor_y;
char current_filename[EDITOR_FILENAME_MAX + 1];
int has_filename;
int has_unsaved_changes;

editor_syntax_highlighting current_syntax;

static char **document;
static char **load_buffer;
static int *load_line_lengths;
static char *document_storage;
static char *load_storage;
static int document_rows;
static int document_columns;

static int editor_rows(void)
{
    return editor_api->screen_height - EDITOR_START_Y - 1;
}

int editor_columns(void)
{
    return editor_api->screen_width - 2;
}

int editor_buffers_init(const mydos_user_api_t *api)
{
    int rows = api->screen_height - EDITOR_START_Y - 1;
    int columns = api->screen_width - 2;
    if (api->heap_alloc == 0 || api->heap_free == 0 || rows <= 0 ||
        columns <= 0 || (uint32_t)rows > UINT32_MAX / (uint32_t)columns ||
        (uint32_t)rows > UINT32_MAX / sizeof(char *) ||
        (uint32_t)rows > UINT32_MAX / sizeof(int))
    {
        return 0;
    }

    uint32_t row_count = (uint32_t)rows;
    uint32_t column_count = (uint32_t)columns;
    uint32_t cell_count = row_count * column_count;
    line_lengths = api->heap_alloc(row_count * sizeof(*line_lengths));
    load_line_lengths = api->heap_alloc(row_count * sizeof(*load_line_lengths));
    document = api->heap_alloc(row_count * sizeof(*document));
    load_buffer = api->heap_alloc(row_count * sizeof(*load_buffer));
    document_storage = api->heap_alloc(cell_count);
    load_storage = api->heap_alloc(cell_count);
    if (line_lengths == 0 || load_line_lengths == 0 || document == 0 ||
        load_buffer == 0 || document_storage == 0 || load_storage == 0)
    {
        editor_buffers_free(api);
        return 0;
    }

    document_rows = rows;
    document_columns = columns;
    for (int row = 0; row < rows; row++)
    {
        document[row] = document_storage + (uint32_t)row * column_count;
        load_buffer[row] = load_storage + (uint32_t)row * column_count;
        line_lengths[row] = 0;
        load_line_lengths[row] = 0;
        for (int column = 0; column < columns; column++)
        {
            document[row][column] = '\0';
            load_buffer[row][column] = '\0';
        }
    }
    return 1;
}

void editor_buffers_free(const mydos_user_api_t *api)
{
    if (api == 0 || api->heap_free == 0)
    {
        return;
    }
    if (line_lengths != 0)
        api->heap_free(line_lengths);
    if (load_line_lengths != 0)
        api->heap_free(load_line_lengths);
    if (document != 0)
        api->heap_free(document);
    if (load_buffer != 0)
        api->heap_free(load_buffer);
    if (document_storage != 0)
        api->heap_free(document_storage);
    if (load_storage != 0)
        api->heap_free(load_storage);
    line_lengths = 0;
    load_line_lengths = 0;
    document = 0;
    load_buffer = 0;
    document_storage = 0;
    load_storage = 0;
    document_rows = 0;
    document_columns = 0;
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

void editor_clear(void)
{
    char blank[editor_api->screen_width + 1];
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

void show_status(const char *message, uint8_t color)
{
    int width = editor_api->screen_width - EDITOR_STATUS_X - 1;
    if (width <= 0)
    {
        return;
    }
    char blank[width + 1];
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

int confirm(const char *message)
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

void save_file(void)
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
    current_syntax = detect_syntax(current_filename);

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

editor_load_status load_document(const char *filename)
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

    for (int y = 0; y < document_rows; y++)
    {
        load_line_lengths[y] = 0;
        for (int x = 0; x < document_columns; x++)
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

    for (int y = 0; y < document_rows; y++)
    {
        line_lengths[y] = load_line_lengths[y];
        for (int x = 0; x < document_columns; x++)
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
    current_syntax = detect_syntax(current_filename);
    cursor_x = 0;
    cursor_y = 0;
    return EDITOR_LOAD_OK;
}

int open_file(void)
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


void draw_document_line(int row, int columns)
{
    int length = line_lengths[row];
    if (length > columns)
        length = columns;
        

  	// Step 1: pick a color for every character on this line.
    uint8_t colors[columns];
    if (current_syntax == SYNTAX_CONFIG)
        color_conf_line(document[row], length, colors);
    else if (current_syntax == SYNTAX_C)
        color_c_line(document[row], length, colors);
    else
        for (int i = 0; i < length; ++i)
            colors[i] = WHITE;

	// Step 2: group consecutive characters that have the same color
	// and print each group in one call (much faster than 1 char at a time).
    int screen_y = EDITOR_START_Y + row;
	char run[columns + 1];
    int col = 0;
    while (col < length)
	{
        uint8_t run_color = colors[col];
        int run_start = col;
	    int run_len = 0;

        while (col < length && colors[col] == run_color)
            run[run_len++] = document[row][col++];
        run[run_len] = '\0';

  	    editor_api->print(run, run_color, EDITOR_START_X + run_start, screen_y);
    }

  	// Step 3: fill the rest of the row with spaces so old deleted text disappears.
  	if (length < columns)
    {
	    int blank_len = columns - length;
            for (int i = 0; i < blank_len; ++i)
		        run[i] = ' ';
	    run[blank_len] = '\0';
  	    editor_api->print(run, LIGHT_GREY, EDITOR_START_X + length, screen_y);
    }
}

void draw_document(void)
{
    int rows = editor_rows();
    int columns = editor_columns();

    for (int row = 0; row < rows; row++)
        draw_document_line(row, columns);
        
    int display_x = EDITOR_START_X + cursor_x;
    if (display_x > EDITOR_START_X + columns - 1)
  	    display_x = EDITOR_START_X + columns - 1;

  	editor_move_cursor(display_x, EDITOR_START_Y + cursor_y);
}

void insert_character(int row, int column, char character)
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

void delete_character(int row, int column)
{
    for (int x = column; x < line_lengths[row] - 1; x++)
    {
        document[row][x] = document[row][x + 1];
    }
    line_lengths[row]--;
}

int split_line(int row, int column)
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

int join_with_previous_line(int row)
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

void editor_ui(void)
{
    editor_clear();
    int width = editor_api->screen_width;
    int height = editor_api->screen_height;
    for (int y = 0; y < height; y++)
    {
        editor_api->print("|", 0x07, 0, y);
        editor_api->print("|", 0x07, width - 1, y);
    }
    char border[width + 1];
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

int editor_ends_with(const char *text, const char *file_extension)
{
    int text_length = editor_strlen(text);
    int file_extension_length = editor_strlen(file_extension);

    // check if the file name is shorter than the file extension 
    if (file_extension_length > text_length)
        return 0;
    
    int start = text_length - file_extension_length; // jump to where the file extension would begin

    for (int i = 0; i < file_extension_length; ++i) // compare each character of the extension from left to right
    {
        if (text[start + i] != file_extension[i])
            return 0;
    }
    return 1;
}

editor_syntax_highlighting detect_syntax(const char *filename)
{
    // .cfg .conf and .config
    if (editor_ends_with(filename, ".cfg") ||
        editor_ends_with(filename, ".conf") ||
        editor_ends_with(filename, ".config"))
    {
        return SYNTAX_CONFIG;
    }
    // .c and .h
    if (editor_ends_with(filename, ".c") ||
        editor_ends_with(filename, ".h"))
    {
        return SYNTAX_C;
    }
    return SYNTAX_REGULAR;
}

void color_conf_line(const char *line, int length, uint8_t *colors)
{
    // starting by seting every character to white
    for (int i = 0; i < length; ++i)
    {
        colors[i] = WHITE;
    }

    // skip leading spackes
    int start = 0;
    while (start < length && line[start] == ' ')
        ++start;
    if (start >= length)
        return;

    // if a line starts with # or ; then color the rest of it light grey
    if (line[start] == '#' || line[start] == ';')
    {
        for (int i = start; i < length; ++i)
            colors[i] = LIGHT_GREY;
        return;
    }

    // look for = so we can color a=b
    for (int i = start; i < length; ++i)
    {
        if (line[i] == '=')
        {
            // everything before stays white
            for (int before_eq = start; before_eq < i; ++before_eq)
                colors[before_eq] = WHITE;
            colors[i] = RED; // the equals sign itself becomes red
            // everything after green
            for (int after_eq = i + 1; after_eq < length; ++after_eq)
            {
                if (line[after_eq] == '"') // anything wrapped in "" becomes brown (orange-ish in VGA)
                {
                    colors[after_eq] = BROWN;
                    ++after_eq;
                    while (after_eq < length)
                    {
                        colors[after_eq] = BROWN;
                        if (line[after_eq] == '"')
                            break;
                        ++after_eq;
                    }
                    continue;
                }
                if (line[after_eq] == '#' || line[after_eq] == ';') // EXCEPT for inline comments
                {
                    for (int inline_cmt = after_eq; inline_cmt < length; ++inline_cmt)
                        colors[inline_cmt] = LIGHT_GREY;
                    break;
                }
                colors[after_eq] = GREEN;
            }

            return;
        }
    }
}

int is_digit(char c)
{
    return c >= '0' && c <= '9';
}

int is_ident_start(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

int is_ident_char(char c)
{
    return is_ident_start(c) || is_digit(c);
}

int is_c_keyword(const char *word, int length)
{
    static const char *const keywords[] = {
        "if", "else", "for", "while", "do", "switch", "case", "default",
        "break", "continue", "return", "int", "char", "void", "short",
        "long", "float", "double", "unsigned", "signed", "const", "static",
        "struct", "enum", "typedef", "sizeof"};
    int count = (int)(sizeof(keywords) / sizeof(keywords[0]));
    for (int i = 0; i < count; ++i)
    {
        const char *kw = keywords[i];
        if (editor_strlen(kw) != length)
            continue;
        int match = 1;
        for (int j = 0; j < length; ++j)
        {
            if (word[j] != kw[j])
            {
                match = 0;
                break;
            }
        }
        if (match)
            return 1;
    }
    return 0;
}

void color_c_line(const char *line, int length, uint8_t *colors)
{
    // start by setting every character to white
    for (int i = 0; i < length; ++i)
        colors[i] = WHITE;

    // skip leading spaces
    int start = 0;
    while (start < length && line[start] == ' ')
        ++start;
    if (start >= length)
        return;

    // preprocessor line (#include, #define, etc.) -> light magenta
    if (line[start] == '#')
    {
        for (int i = start; i < length; ++i)
            colors[i] = LIGHT_MAGENTA;
        return;
    }

    for (int i = 0; i < length; ++i)
    {
        // line comment (// ...) -> light grey
        if (line[i] == '/' && i + 1 < length && line[i + 1] == '/')
        {
            for (int c = i; c < length; ++c)
                colors[c] = LIGHT_GREY;
            break;
        }

        // string or char literal ("..." or '...') -> brown (orange-ish)
        if (line[i] == '"' || line[i] == '\'')
        {
            char quote = line[i];
            colors[i] = BROWN;
            ++i;
            while (i < length)
            {
                colors[i] = BROWN;
                if (line[i] == '\\' && i + 1 < length)
                {
                    ++i;
                    colors[i] = BROWN;
                    ++i;
                    continue;
                }
                if (line[i] == quote)
                    break;
                ++i;
            }
            continue;
        }

        // number -> yellow
        if (is_digit(line[i]))
        {
            while (i < length && (is_ident_char(line[i]) || line[i] == '.'))
            {
                colors[i] = YELLOW;
                ++i;
            }
            --i;
            continue;
        }

        // identifier / keyword -> light cyan for keywords
        if (is_ident_start(line[i]))
        {
            int word_start = i;
            while (i < length && is_ident_char(line[i]))
                ++i;
            if (is_c_keyword(line + word_start, i - word_start))
            {
                for (int j = word_start; j < i; ++j)
                    colors[j] = LIGHT_CYAN;
            }
            --i;
        }
    }
}
