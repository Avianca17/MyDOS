#include <lib/user_api.h>
#include <mydos.h>
#include "string_helpers.h"

static void date_append_time(char *out, uint32_t *position, uint8_t hour, uint8_t minute, uint8_t second)
{
    out[(*position)++] = (char)(48 + hour / 10u);
    out[(*position)++] = (char)(48 + hour % 10u);
    out[(*position)++] = 58;
    out[(*position)++] = (char)(48 + minute / 10u);
    out[(*position)++] = (char)(48 + minute % 10u);
    out[(*position)++] = 58;
    out[(*position)++] = (char)(48 + second / 10u);
    out[(*position)++] = (char)(48 + second % 10u);
}

static void date_append_date(char *out, uint32_t *position,
                             uint8_t day, uint8_t month, uint8_t year)
{
    out[(*position)++] = (char)(48 + day / 10u);
    out[(*position)++] = (char)(48 + day % 10u);
    out[(*position)++] = 47;
    out[(*position)++] = (char)(48 + month / 10u);
    out[(*position)++] = (char)(48 + month % 10u);
    out[(*position)++] = 47;
    out[(*position)++] = (char)(48 + year / 10u);
    out[(*position)++] = (char)(48 + year % 10u);
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->println == 0 || api->version < 12 ||
        api->get_time == 0 || api->get_date == 0)
    {
        return 1;
    }
    if (argc > 2 || (argc == 2 &&
                     !equal(argv[1], "-t") && !equal(argv[1], "--time") &&
                     !equal(argv[1], "-d") && !equal(argv[1], "--date") &&
                     !equal(argv[1], "-12") && !equal(argv[1], "--12h") &&
                     !equal(argv[1], "-h") && !equal(argv[1], "--help")))
    {
        api->println("Usage: date [-t|--time] [-d|--date] [-12|--12h]", WHITE);
        return 0;
    }
    if (argc == 2 && (equal(argv[1], "-h") || equal(argv[1], "--help")))
    {
        api->println("Usage: date [-t|--time] [-d|--date] [-12|--12h]", WHITE);
        return 0;
    }

    uint8_t hour, minute, second, day, month, year;
    if (!api->get_time(&hour, &minute, &second) ||
        !api->get_date(&day, &month, &year))
    {
        api->println("date: could not read the clock", RED);
        return 0;
    }

    int show_time = 1;
    int show_date = 1;
    int format_12h = argc == 2 &&
                     (equal(argv[1], "-12") || equal(argv[1], "--12h"));
    int is_pm = format_12h && hour >= 12;
    if (argc == 2 && (equal(argv[1], "-t") || equal(argv[1], "--time")))
    {
        show_date = 0;
    }
    else if (argc == 2 && (equal(argv[1], "-d") || equal(argv[1], "--date")))
    {
        show_time = 0;
    }
    if (format_12h)
    {
        if (hour >= 12)
        {
            if (hour > 12)
                hour -= 12;
        }
        else if (hour == 0)
        {
            hour = 12;
        }
    }

    char output[40];
    uint32_t position = 0;
    if (show_time)
    {
        date_append_time(output, &position, hour, minute, second);
        if (format_12h)
        {
            output[position++] = 32;
            output[position++] = (char)(is_pm ? 80 : 65);
            output[position++] = 77;
        }
    }
    if (show_time && show_date)
    {
        output[position++] = 44;
        output[position++] = 32;
    }
    if (show_date)
    {
        date_append_date(output, &position, day, month, year);
    }
    output[position] = 0;
    api->println(output, WHITE);
    return 0;
}
