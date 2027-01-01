#include <cmd/cmd.h>

#define FIND_PATH_CAPACITY 280u
#define FIND_MAX_DEPTH 24

static char find_query[128];
static unsigned int find_matches;

static char find_lower(char character)
{
    if (character >= 'A' && character <= 'Z')
    {
        return (char)(character - 'A' + 'a');
    }
    return character;
}

static int find_contains(const char *text, const char *query)
{
    if (query[0] == '\0') return 1;

    for (unsigned int start = 0; text[start] != '\0'; start++)
    {
        unsigned int offset = 0;
        while (query[offset] != '\0' && text[start + offset] != '\0' &&
               find_lower(text[start + offset]) == find_lower(query[offset]))
        {
            offset++;
        }
        if (query[offset] == '\0') return 1;
    }
    return 0;
}

static int find_join_path(char *out, const char *directory, const char *name)
{
    unsigned int position = 0;
    while (directory[position] != '\0' && position + 1 < FIND_PATH_CAPACITY)
    {
        out[position] = directory[position];
        position++;
    }
    if (directory[position] != '\0') return 0;

    if (position > 0 && out[position - 1] != '/' && out[position - 1] != ':' &&
        position + 1 < FIND_PATH_CAPACITY)
    {
        out[position++] = '/';
    }
    while (*name != '\0' && position + 1 < FIND_PATH_CAPACITY)
    {
        out[position++] = *name++;
    }
    if (*name != '\0') return 0;
    out[position] = '\0';
    return 1;
}

static void find_walk(const char *path, int depth, int *cursor_y)
{
    DIR directory;
    FILINFO info;
    FRESULT result = f_opendir(&directory, path);
    if (result != FR_OK) return;

    while ((result = f_readdir(&directory, &info)) == FR_OK && info.fname[0] != '\0')
    {
        if (strcmp(info.fname, ".") == 0 || strcmp(info.fname, "..") == 0) continue;

        char child_path[FIND_PATH_CAPACITY];
        if (!find_join_path(child_path, path, info.fname)) continue;

        if (find_contains(info.fname, find_query))
        {
            println(child_path, (info.fattrib & AM_DIR) ? LIGHT_BLUE : WHITE, 0, cursor_y);
            find_matches++;
        }
        if ((info.fattrib & AM_DIR) != 0 && depth < FIND_MAX_DEPTH)
        {
            find_walk(child_path, depth + 1, cursor_y);
        }
    }
    f_closedir(&directory);
}

void cmd_find(char *args, int *cursor_y)
{
    char *input = args;
    char *query = cmd_next_token(&input);
    char *root = cmd_next_token(&input);
    if (query == 0 || cmd_next_token(&input) != 0)
    {
        println("Usage: find <name-part> [directory]", RED, 0, cursor_y);
        return;
    }

    unsigned int length = (unsigned int)strlen(query);
    if (length >= sizeof(find_query))
    {
        println("find: search text is too long.", RED, 0, cursor_y);
        return;
    }
    memcpy(find_query, query, length + 1);

    if (root == 0) root = ".";
    find_matches = 0;
    find_walk(root, 0, cursor_y);
    if (find_matches == 0)
    {
    }
}
