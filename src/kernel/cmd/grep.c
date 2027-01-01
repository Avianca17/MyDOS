#include <cmd/cmd.h>

#define GREP_LINE_CAPACITY (VGA_MAX_WIDTH + 1u)

static char grep_lower(char character)
{
    if (character >= 'A' && character <= 'Z')
    {
        return (char)(character - 'A' + 'a');
    }
    return character;
}

static int grep_contains(const char *line, const char *query)
{
    for (unsigned int start = 0; line[start] != '\0'; start++)
    {
        unsigned int offset = 0;
        while (query[offset] != '\0' && line[start + offset] != '\0' &&
               grep_lower(line[start + offset]) == grep_lower(query[offset]))
        {
            offset++;
        }
        if (query[offset] == '\0') return 1;
    }
    return query[0] == '\0';
}

static void grep_print_line(const char *line, const char *query,
                            int *cursor_y, unsigned int *matches)
{
    if (grep_contains(line, query))
    {
        println(line, WHITE, 0, cursor_y);
        (*matches)++;
    }
}

void cmd_grep(char *args, int *cursor_y)
{
    char *input = args;
    char *query = cmd_next_token(&input);
    char *path = cmd_next_token(&input);
    if (query == 0 || path == 0 || cmd_next_token(&input) != 0)
    {
        println("Usage: grep <text> <file>", RED, 0, cursor_y);
        return;
    }

    FIL file;
    FRESULT result = f_open(&file, path, FA_READ);
    if (result != FR_OK)
    {
        println("grep: Could not open file.", RED, 0, cursor_y);
        return;
    }

    char line[GREP_LINE_CAPACITY];
    char buffer[128];
    unsigned int line_length = 0;
    unsigned int matches = 0;
    int line_overflow = 0;
    UINT bytes_read = 0;

    do
    {
        result = f_read(&file, buffer, sizeof(buffer), &bytes_read);
        if (result != FR_OK) break;

        for (UINT i = 0; i < bytes_read; i++)
        {
            char character = buffer[i];
            if (character == '\n')
            {
                if (line_length > 0 && line[line_length - 1] == '\r') line_length--;
                line[line_length] = '\0';
                grep_print_line(line, query, cursor_y, &matches);
                line_length = 0;
                line_overflow = 0;
            }
            else if (line_length + 1 < sizeof(line))
            {
                line[line_length++] = character;
            }
            else
            {
                line_overflow = 1;
            }
        }
    } while (bytes_read > 0);

    if (result == FR_OK && (line_length > 0 || line_overflow))
    {
        line[line_length] = '\0';
        grep_print_line(line, query, cursor_y, &matches);
    }
    f_close(&file);

    if (result != FR_OK)
    {
        println("grep: Error reading file.", RED, 0, cursor_y);
    }
    else if (matches == 0)
    {
        println("grep: No matching lines.", LIGHT_GREY, 0, cursor_y);
    }
}
