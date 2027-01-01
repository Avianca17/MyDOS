#include <cmd/cmd.h>

static unsigned int boot_seconds;
static int uptime_initialized;

void cmd_uptime_init(void)
{
    unsigned char sec = bcd2dec(rtc_read(0x00));
    unsigned char min = bcd2dec(rtc_read(0x02));
    unsigned char hr = bcd2dec(rtc_read(0x04));

    boot_seconds = rtcts(hr, min, sec);
    uptime_initialized = 1;
}

unsigned int cmd_elapsed_uptime_seconds(void)
{
    if (!uptime_initialized)
    {
        cmd_uptime_init();
    }

    unsigned char sec = bcd2dec(rtc_read(0x00));
    unsigned char min = bcd2dec(rtc_read(0x02));
    unsigned char hr = bcd2dec(rtc_read(0x04));
    unsigned int now_seconds = rtcts(hr, min, sec);

    if (now_seconds < boot_seconds)
    {
        now_seconds += 86400u;
    }

    return now_seconds - boot_seconds;
}

void cmd_format_short_uptime(unsigned int elapsed, char *out)
{
    unsigned int days = elapsed / 86400u;
    unsigned int hours = (elapsed % 86400u) / 3600u;
    unsigned int minutes = (elapsed % 3600u) / 60u;
    unsigned int seconds = elapsed % 60u;
    int pos = 0;

    if (days > 0)
    {
        char days_buf[16];
        append_uint(days_buf, days);
        for (int i = 0; days_buf[i] != '\0'; i++)
        {
            out[pos++] = days_buf[i];
        }
        out[pos++] = 'd';
        out[pos++] = ' ';
    }

    out[pos++] = (char)('0' + hours / 10);
    out[pos++] = (char)('0' + hours % 10);
    out[pos++] = ':';
    out[pos++] = (char)('0' + minutes / 10);
    out[pos++] = (char)('0' + minutes % 10);
    out[pos++] = ':';
    out[pos++] = (char)('0' + seconds / 10);
    out[pos++] = (char)('0' + seconds % 10);
    out[pos] = '\0';
}
