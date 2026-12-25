#include "uptime_helpers.h"

void uptime_append_text(char *out, uint32_t *position, const char *text)
{
    while (*text != 0)
    {
        out[(*position)++] = *text++;
    }
}

void uptime_append_uint(char *out, uint32_t *position, uint32_t value)
{
    char digits[10];
    uint32_t count = 0;
    do
    {
        digits[count++] = (char)(48 + value % 10u);
        value /= 10u;
    } while (value != 0 && count < sizeof(digits));
    while (count > 0)
    {
        out[(*position)++] = digits[--count];
    }
}

void uptime_append_clock(char *out, uint32_t *position, uint32_t value)
{
    out[(*position)++] = (char)(48 + value / 10u);
    out[(*position)++] = (char)(48 + value % 10u);
}
