#include <lib/user_api.h>

#define MATRIX_MAX_WIDTH 160
#define MATRIX_MAX_HEIGHT 60
#define MATRIX_GREEN 0x02
#define MATRIX_LIGHT_GREEN 0x0A
#define MATRIX_WHITE 0x0F

static uint32_t random_state = 0xC0FFEEu;

static uint32_t matrix_random(void)
{
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static char matrix_glyph(void)
{
    static const char glyphs[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ@#$%&*+-=<>?";
    return glyphs[matrix_random() % (sizeof(glyphs) - 1)];
}

static int matrix_api_valid(const mydos_user_api_t *api)
{
    return api != 0 && api->version >= 4 && api->print != 0 &&
           api->getchar != 0 && api->println != 0 &&
           api->screen_width >= 1 && api->screen_width <= MATRIX_MAX_WIDTH &&
           api->screen_height >= 2 && api->screen_height <= MATRIX_MAX_HEIGHT;
}

static void matrix_clear_display(const mydos_user_api_t *api)
{
    char row[MATRIX_MAX_WIDTH + 1];
    for (int x = 0; x < api->screen_width; x++)
    {
        row[x] = ' ';
    }
    row[api->screen_width] = '\0';
    for (int y = 0; y < api->screen_height; y++)
    {
        api->print(row, MATRIX_LIGHT_GREEN, 0, y);
    }
}

static void matrix_init_columns(int *heads, int *tails, int width, int height)
{
    for (int x = 0; x < width; x++)
    {
        heads[x] = (int)(matrix_random() % (uint32_t)height);
        tails[x] = 4 + (int)(matrix_random() % 12u);
    } // hi
}

static void matrix_make_footer(char *footer, int width)
{
    for (int x = 0; x < width; x++)
    {
        footer[x] = ' ';
    }
    footer[width] = '\0';
    static const char message[] = "";
    for (int x = 0; x < width && message[x] != '\0'; x++)
    {
        footer[x] = message[x];
    }
}

static void matrix_draw_frame(const mydos_user_api_t *api, int *heads,
                              int *tails, char *head_glyphs, char *row,
                              const char *footer)
{
    for (int x = 0; x < api->screen_width; x++)
    {
        head_glyphs[x] = matrix_glyph();
    }

    for (int y = 0; y < api->screen_height - 1; y++)
    {
        for (int x = 0; x < api->screen_width; x++)
        {
            int distance = heads[x] - y;
            if (distance == 0)
            {
                row[x] = head_glyphs[x];
            }
            else if (distance > 0 && distance < tails[x] &&
                     (matrix_random() & 3u) != 0)
            {
                row[x] = matrix_glyph();
            }
            else
            {
                row[x] = ' ';
            }
        }
        row[api->screen_width] = '\0';
        api->print(row, MATRIX_GREEN, 0, y);
    }

    for (int x = 0; x < api->screen_width; x++)
    {
        if (heads[x] >= 0 && heads[x] < api->screen_height - 1)
        {
            char glyph[2] = {head_glyphs[x], '\0'};
            api->print(glyph, MATRIX_WHITE, x, heads[x]);
        }
        heads[x] += (matrix_random() & 7u) == 0 ? 2 : 1;
        if (heads[x] - tails[x] >= api->screen_height - 1)
        {
            heads[x] = -(int)(matrix_random() % (uint32_t)api->screen_height);
            tails[x] = 4 + (int)(matrix_random() % 12u);
        }
    }

    api->print(footer, MATRIX_LIGHT_GREEN, 0, api->screen_height - 1);
    for (volatile uint32_t delay = 0; delay < 150000u; delay++)
    {
    }
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    int heads[MATRIX_MAX_WIDTH];
    int tails[MATRIX_MAX_WIDTH];
    char head_glyphs[MATRIX_MAX_WIDTH];
    char row[MATRIX_MAX_WIDTH + 1];
    char footer[MATRIX_MAX_WIDTH + 1];
    (void)argc;
    (void)argv;

    if (!matrix_api_valid(api))
    {
        return 1;
    }

    matrix_init_columns(heads, tails, api->screen_width, api->screen_height);
    matrix_make_footer(footer, api->screen_width);
    matrix_clear_display(api);
    for (;;)
    {
        int key = api->getchar();
        if (key == 27 || key == 'q' || key == 'Q')
        {
            break;
        }
        matrix_draw_frame(api, heads, tails, head_glyphs, row, footer);
    }

    matrix_clear_display(api);
    return 0;
}