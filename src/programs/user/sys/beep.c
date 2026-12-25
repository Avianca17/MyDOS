#include <lib/user_api.h>

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    (void)argc;
    (void)argv;
    if (api == 0 || api->version < 11 || api->beep == 0)
    {
        return 1;
    }
    api->beep();
    return 0;
}
