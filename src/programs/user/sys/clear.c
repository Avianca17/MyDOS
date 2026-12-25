#include <lib/user_api.h>
#include <mydos.h>
#include "string_helpers.h"

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->clear_screen == 0 || api->cursor_y == 0)
    {
        return 1;
    }
    api->clear_screen();
    *api->cursor_y = 0;

    if (argc > 1 && (equal(argv[1], "-dl") || equal(argv[1], "--draw-logo")))
    {
        if (api->version < 11 || api->print_logo_at == 0)
        {
            return 1;
        }
        api->print_logo_at(0, 0);
        *api->cursor_y = 7;
    }
    return 0;
}
