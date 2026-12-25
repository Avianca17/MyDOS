#include <lib/user_api.h>

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    (void)argc;
    (void)argv;
    if (api == 0 || api->version < 11 || api->print_logo_at == 0 ||
        api->cursor_y == 0 || api->scroll == 0)
    {
        return 1;
    }
    api->print_logo_at(0, *api->cursor_y);
    *api->cursor_y += 6;
    api->scroll(api->cursor_y);
    return 0;
}
