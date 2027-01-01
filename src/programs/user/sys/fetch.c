#include <lib/user_api.h>
#include <mydos.h>
#include <version.h>
#include "string_helpers.h"

/* Convert an unsigned number to decimal text without relying on libc. */
static void format_uint(unsigned int value, char *out)
{
    /* Repeated division finds digits from right to left. */
    char reversed[16];
    unsigned int length = 0;
    do
    {
        reversed[length++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value > 0);

    /* Reverse the collected digits into normal reading order. */
    for (unsigned int i = 0; i < length; i++)
    {
        out[i] = reversed[length - i - 1];
    }
    out[length] = '\0';
}

/* Load the release string from the system configuration. */
static const char *get_mydos_version(const mydos_user_api_t *api,
                                     char version[64])
{
    static const char fallback[] = KERNEL_VERSION;
    if (api->file_open == 0 || api->file_read == 0 ||
        api->file_close == 0)
    {
        return fallback;
    }

    void *file = api->file_open("/etc/mydos/configuration.conf",
                                MYDOS_FILE_READ);
    if (file == 0)
    {
        return fallback;
    }

    char config[2048];
    int32_t count = api->file_read(file, config, sizeof(config) - 1);
    api->file_close(file);
    if (count <= 0 || count >= (int32_t)sizeof(config))
    {
        return fallback;
    }
    config[count] = '\0';

    char *line = config;
    while (*line != '\0')
    {
        char *end = line;
        while (*end != '\0' && *end != '\n' && *end != '\r')
        {
            end++;
        }
        if (end - line >= 14 &&
            line[0] == 'm' && line[1] == 'y' && line[2] == 'd' &&
            line[3] == 'o' && line[4] == 's' && line[5] == '-' &&
            line[6] == 'v' && line[7] == 'e' && line[8] == 'r' &&
            line[9] == 's' && line[10] == 'i' && line[11] == 'o' &&
            line[12] == 'n')
        {
            char *value = line + 13;
            while (value < end && (*value == ' ' || *value == '\t'))
            {
                value++;
            }
            if (value < end && *value == '=')
            {
                value++;
                while (value < end && (*value == ' ' || *value == '\t'))
                {
                    value++;
                }
                unsigned int length = 0;
                while (value < end && length + 1 < 64)
                {
                    version[length++] = *value++;
                }
                while (length > 0 &&
                       (version[length - 1] == ' ' ||
                        version[length - 1] == '\t'))
                {
                    length--;
                }
                version[length] = '\0';
                if (length > 0)
                {
                    return version;
                }
            }
        }
        line = (*end == '\0') ? end : end + 1;
    }
    return fallback;
}

/* Read the full CPU brand string, or the vendor ID on older processors. */
static void get_cpu_name(char out[49])
{
    unsigned int eax;
    unsigned int ebx;
    unsigned int ecx;
    unsigned int edx;

    /* Extended leaf 0 reports the highest extended CPUID leaf supported. */
    __asm__ volatile("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
                     : "a"(0x80000000u));
    if (eax >= 0x80000004u)
    {
        /* Leaves 2, 3, and 4 each provide 16 bytes of the brand string. */
        unsigned int words[12];
        for (unsigned int leaf = 0; leaf < 3; leaf++)
        {
            __asm__ volatile("cpuid"
                             : "=a"(words[leaf * 4]),
                               "=b"(words[leaf * 4 + 1]),
                               "=c"(words[leaf * 4 + 2]),
                               "=d"(words[leaf * 4 + 3])
                             : "a"(0x80000002u + leaf));
        }
        /* Unpack each register's four bytes into the output string. */
        for (unsigned int i = 0; i < 48; i++)
        {
            out[i] = (char)(words[i / 4] >> ((i % 4) * 8));
        }
        out[48] = '\0';

        /* Remove leading and trailing spaces used to pad the CPUID string. */
        unsigned int start = 0;
        while (out[start] == ' ')
        {
            start++;
        }
        if (start > 0)
        {
            unsigned int i = 0;
            do
            {
                out[i] = out[i + start];
            } while (out[i++] != '\0');
        }
        unsigned int end = 0;
        while (out[end] != '\0')
        {
            end++;
        }
        while (end > 0 && out[end - 1] == ' ')
        {
            out[--end] = '\0';
        }
        return;
    }

    /* Fallback: standard CPUID leaf 0 returns a 12-character vendor ID. */
    __asm__ volatile("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(0));
    for (unsigned int i = 0; i < 4; i++)
    {
        out[i] = (char)(ebx >> (i * 8));
        out[i + 4] = (char)(edx >> (i * 8));
        out[i + 8] = (char)(ecx >> (i * 8));
    }
    out[12] = '\0';
}


/* Keep values inside the table's 42-column value field. */
static void print_value(const mydos_user_api_t *api, const char *value,
                        unsigned char color, int x, int y)
{
    char field[43];
    unsigned int length = 0;
    while (value[length] != '\0' && length < 42)
    {
        field[length] = value[length];
        length++;
    }
    if (value[length] != '\0')
    {
        length = 39;
        field[length++] = '.';
        field[length++] = '.';
        field[length++] = '.';
    }
    field[length] = '\0';
    api->print(field, color, x, y);
}

static void draw_mascot(const mydos_user_api_t *api, int x, int y)
{
    static const char *const rows[] = {
        "       X", "      /", "      |", "   -----------",
        " #-------------#", "  |           |", "  |   >    <  |",
        "  |           |", "  |           |", "  |/\\/\\/\\/\\/\\/|"};
    static const unsigned char propeller_colors[] = {
        BLUE, BLUE, BLUE, BLUE, YELLOW, YELLOW,
        YELLOW, YELLOW, RED, RED, RED};

    for (unsigned int row = 0; row < 10; row++)
    {
        api->print(rows[row], WHITE, x, y + (int)row);
    }
    for (unsigned int i = 0; i < 11; i++)
    {
        api->print("-", propeller_colors[i], x + 3 + (int)i, y + 3);
    }
    api->print("#", WHITE, x + 1, y + 4);
    api->print("#", WHITE, x + 15, y + 4);
    for (unsigned int i = 0; i < 13; i++)
    {
        api->print("-", GREEN, x + 2 + (int)i, y + 4);
    }
}

static void axo(const mydos_user_api_t *api, int x, int y)
{
    /*
    ___    
  /     \  
 /       \ 
|         |
|         |
 \       /
  \_____/
   */
    api->print("___", WHITE, x + 5, y);
    api->print("/     \\", WHITE, x + 3, y + 1);
    api->print("/       \\", WHITE, x + 2, y + 2);
    api->print("|         |", WHITE, x + 1, y + 3);
    api->print("|         |", WHITE, x + 1, y + 4);
    api->print("\\       /", WHITE, x + 2, y + 5);
    api->print("\\_____/", WHITE, x + 3, y + 6);
    api->print("hi lol", WHITE, x+4, y+7);
}

/* Format seconds as HH:MM:SS, adding a day prefix when uptime exceeds a day. */
static void format_short_uptime(unsigned int elapsed, char *out)
{
    /* Split the total into days and the remaining clock time. */
    unsigned int days = elapsed / 86400u;
    unsigned int hours = (elapsed % 86400u) / 3600u;
    unsigned int minutes = (elapsed % 3600u) / 60u;
    unsigned int seconds = elapsed % 60u;
    unsigned int pos = 0;

    if (days > 0)
    {
        char days_buf[16];
        format_uint(days, days_buf);
        for (unsigned int i = 0; days_buf[i] != '\0'; i++)
        {
            out[pos++] = days_buf[i];
        }
        out[pos++] = 'd';
        out[pos++] = ' ';
    }

    out[pos++] = (char)('0' + hours / 10u);
    out[pos++] = (char)('0' + hours % 10u);
    out[pos++] = ':';
    out[pos++] = (char)('0' + minutes / 10u);
    out[pos++] = (char)('0' + minutes % 10u);
    out[pos++] = ':';
    out[pos++] = (char)('0' + seconds / 10u);
    out[pos++] = (char)('0' + seconds % 10u);
    out[pos] = '\0';
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    /* fetch does not use command-line arguments. */
    //(void)argc;
    //(void)argv;

    /* Check API version and callbacks before calling any of them. */
    if (api == 0 || api->version < 15 || api->cursor_y == 0 ||
        api->print == 0 || api->scroll == 0 ||
        api->get_uptime_seconds == 0 || api->get_total_ram_mb == 0 ||
        api->get_username == 0 || api->get_hostname == 0)
    {
        return 1;
    }

    char cpu_name[49];
    char ram_buf[32];
    char uptime_buf[32];
    char mydos_version[64];

    /* Ask the kernel for system values, then prepare their display strings. */
    unsigned int ram_mb = api->get_total_ram_mb();

    get_cpu_name(cpu_name);
    format_uint(ram_mb, ram_buf);
    format_short_uptime(api->get_uptime_seconds(), uptime_buf);
    const char *version = get_mydos_version(api, mydos_version);

    /* This pointer refers to the shell's live cursor row. */
    int *cursor_y = api->cursor_y;

    /* Keep the mascot and information table on screen. */
    while (*cursor_y + 23 >= api->screen_height)
    {
        int scroll_y = api->screen_height;
        api->scroll(&scroll_y);
        (*cursor_y)--;
    }

    int logo_y = *cursor_y;
    int table_y = logo_y + 10;
    if (argc == 2 && (equal(argv[1], "axo")))
    {
        axo(api, 31, logo_y);
    } else 
    {
        /* Center the mascot over the table, whose outer columns are 8 through 70. */
        draw_mascot(api, 31, logo_y);
    }

    /* The table fits in 63 columns and starts below the logo. */
    api->print("+--KEYS---------+--VALUES-------------------------------------+", BLUE, 8, table_y);
    api->print("| User          | ", RED, 8, table_y + 1);
    print_value(api, api->get_username(), WHITE, 28, table_y + 1);
    api->print("|", RED, 70, table_y + 1);
    api->print("| Host          | ", GREEN, 8, table_y + 2);
    print_value(api, api->get_hostname(), WHITE, 28, table_y + 2);
    api->print("|", GREEN, 70, table_y + 2);
    api->print("| Kernel        | ", BLUE, 8, table_y + 3);
    print_value(api, version, WHITE, 28, table_y + 3);
    api->print("|", BLUE, 70, table_y + 3);
    api->print("| Shell         | ", YELLOW, 8, table_y + 4);
    print_value(api, SHELL_VERSION, WHITE, 28, table_y + 4);
    api->print("|", YELLOW, 70, table_y + 4);
    api->print("| Uptime        | ", LIGHT_MAGENTA, 8, table_y + 5);
    print_value(api, uptime_buf, WHITE, 28, table_y + 5);
    api->print("|", LIGHT_MAGENTA, 70, table_y + 5);
    api->print("| Processor     | ", MAGENTA, 8, table_y + 6);
    print_value(api, cpu_name, WHITE, 28, table_y + 6);
    api->print("|", MAGENTA, 70, table_y + 6);
    api->print("| Total RAM     | ", LIGHT_BLUE, 8, table_y + 7);
    api->print(ram_buf, WHITE, 28, table_y + 7);
    unsigned int ram_length = 0;
    while (ram_buf[ram_length] != '\0')
    {
        ram_length++;
    }
    api->print(" MB", WHITE, 28 + (int)ram_length, table_y + 7);
    api->print("|", LIGHT_BLUE, 70, table_y + 7);
    api->print("+---------------+---------------------------------------------+", BLUE, 8, table_y + 8);

    /* Draw the color sample centered below the information table. */
    static const char block[] = "**";
    api->print("+-COLORS---------+", BLUE, 31, table_y + 9);
    api->print("| ", BLUE, 31, table_y + 10);
    api->print(block, BLUE, 33, table_y + 10);
    api->print(block, GREEN, 35, table_y + 10);
    api->print(block, CYAN, 37, table_y + 10);
    api->print(block, RED, 39, table_y + 10);
    api->print(block, MAGENTA, 41, table_y + 10);
    api->print(block, BROWN, 43, table_y + 10);
    api->print(block, LIGHT_GREY, 45, table_y + 10);
    api->print("|", BLUE, 48, table_y + 10);

    api->print("| ", BLUE, 31, table_y + 11);
    api->print(block, DARK_GREY, 33, table_y + 11);
    api->print(block, LIGHT_BLUE, 35, table_y + 11);
    api->print(block, LIGHT_GREEN, 37, table_y + 11);
    api->print(block, LIGHT_CYAN, 39, table_y + 11);
    api->print(block, LIGHT_RED, 41, table_y + 11);
    api->print(block, LIGHT_MAGENTA, 43, table_y + 11);
    api->print(block, YELLOW, 45, table_y + 11);
    api->print("|", BLUE, 48, table_y + 11);
    api->print("+----------------+", BLUE, 31, table_y + 12);

    /* Resume the shell below the display and scroll if needed. */
    *cursor_y = table_y + 12;
    api->scroll(cursor_y);
    return 0;
}
