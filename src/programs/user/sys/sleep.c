#include <lib/user_api.h>
#include <mydos.h>

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->println == 0)
    {
        return 1;
    }
    if (argc != 2 || argv[1][0] == 0)
    {
        api->println("Usage: sleep <seconds>", RED);
        return 0;
    }
    if (api->version < 8 || api->wait_ms == 0)
    {
        api->println("sleep: wait service is unavailable", RED);
        return 0;
    }

    uint32_t seconds = 0;
    for (const char *character = argv[1]; *character != 0; character++)
    {
        if (*character < 48 || *character > 57)
        {
            api->println("Usage: sleep <seconds>", RED);
            return 0;
        }
        uint32_t digit = (uint32_t)(*character - 48);
        if (seconds > (4294967u - digit) / 10u)
        {
            api->println("sleep: duration is too large", RED);
            return 0;
        }
        seconds = seconds * 10u + digit;
    }
    api->wait_ms(seconds * 1000u);
    return 0;
}
