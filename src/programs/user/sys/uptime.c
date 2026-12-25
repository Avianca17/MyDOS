#include <lib/user_api.h>
#include <mydos.h>
#include "string_helpers.h"
#include "uptime_helpers.h"


int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->println == 0 || api->version < 13 ||
        api->get_uptime_seconds == 0)
    {
        return 1;
    }
    if (argc > 2 || (argc == 2 &&
        !equal(argv[1], "-p") && !equal(argv[1], "--pretty") &&
        !equal(argv[1], "-s") && !equal(argv[1], "--seconds")))
    {
        api->println("Usage: uptime [-p|--pretty] [-s|--seconds]", WHITE);
        return 0;
    }

    uint32_t elapsed = api->get_uptime_seconds();
    uint32_t days = elapsed / 86400u;
    uint32_t hours = (elapsed % 86400u) / 3600u;
    uint32_t minutes = (elapsed % 3600u) / 60u;
    uint32_t seconds = elapsed % 60u;
    char output[96];
    uint32_t position = 0;

    if (argc == 2 && (equal(argv[1], "-s") || equal(argv[1], "--seconds")))
    {
        uptime_append_uint(output, &position, elapsed);
        uptime_append_text(output, &position, " seconds");
    }
    else if (argc == 2 && (equal(argv[1], "-p") || equal(argv[1], "--pretty")))
    {
        uptime_append_text(output, &position, "up for ");
        uptime_append_uint(output, &position, days);
        uptime_append_text(output, &position, " days ");
        uptime_append_uint(output, &position, hours);
        uptime_append_text(output, &position, " hours ");
        uptime_append_uint(output, &position, minutes);
        uptime_append_text(output, &position, " minutes and ");
        uptime_append_uint(output, &position, seconds);
        uptime_append_text(output, &position, " seconds");
    }
    else
    {
        if (days > 0)
        {
            uptime_append_uint(output, &position, days);
            uptime_append_text(output, &position, "d ");
        }
        uptime_append_clock(output, &position, hours);
        output[position++] = 58;
        uptime_append_clock(output, &position, minutes);
        output[position++] = 58;
        uptime_append_clock(output, &position, seconds);
    }
    output[position] = 0;
    api->println(output, WHITE);
    return 0;
}
