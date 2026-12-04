#include <lib/user_api.h>

#define CLOCK_WIDTH 5
#define CLOCK_HEIGHT 5
#define CLOCK_TEXT_LENGTH 8
#define CLOCK_MAX_SCREEN_WIDTH 160
#define CLOCK_COLOR 0x0A
#define CLOCK_TEXT_COLOR 0x07

static const char *const digit_patterns[10][CLOCK_HEIGHT] = {
    {
        "#####", 
        "#   #", 
        "#   #", 
        "#   #", 
        "#####"},
    {
        "  #  ", 
        " ##  ", 
        "  #  ", 
        "  #  ", 
        "#####"},
    {
        "#####", 
        "    #", 
        "#####", 
        "#    ", 
        "#####"},
    {
        "#####", 
        "    #", 
        "#####", 
        "    #", 
        "#####"},
    {
        "#   #", 
        "#   #", 
        "#####", 
        "    #", 
        "    #"},
    {
        "#####", 
        "#    ", 
        "#####", 
        "    #", 
        "#####"},
    {
        "#####", 
        "#    ", 
        "#####", 
        "#   #", 
        "#####"},
    {
        "#####", 
        "    #", 
        "   # ", 
        "  #  ", 
        " #   "},
    {
        "#####", 
        "#   #", 
        "#####", 
        "#   #", 
        "#####"},
    {
        "#####", 
        "#   #", 
        "#####", 
        "    #", 
        "#####"}
};

static const char *const colon_pattern[CLOCK_HEIGHT] = {
    "     ", 
    "  #  ", 
    "     ", 
    "  #  ", 
    "     "
};

static const char *const a_pattern[CLOCK_HEIGHT] = {
    "#####", 
    "#   #", 
    "#####", 
    "#   #", 
    "#   #"
};

static const char *const p_pattern[CLOCK_HEIGHT] = {
    "#####", 
    "#   #", 
    "#####", 
    "#    ", 
    "#    "
};

static const char *const m_pattern[CLOCK_HEIGHT] = {
    "#   #", 
    "## ##", 
    "# # #", 
    "#   #", 
    "#   #"
};

static const char *clock_pattern_row(char character, int row) {
    if (character >= '0' && character <= '9') {
        return digit_patterns[character - '0'][row];
    }
    if (character == ':') {
        return colon_pattern[row];
    }
    if (character == 'A') {
        return a_pattern[row];
    }
    if (character == 'P') {
        return p_pattern[row];
    }
    if (character == 'M') {
        return m_pattern[row];
    }
    return "     ";
}

static int clock_api_valid(const mydos_user_api_t *api) {
    return api != 0 && api->version >= 5 && api->print != 0 &&
           api->println != 0 && api->get_time != 0 && api->poll_key != 0 &&
           api->screen_width >= CLOCK_TEXT_LENGTH * (CLOCK_WIDTH + 1) &&
           api->screen_width <= CLOCK_MAX_SCREEN_WIDTH &&
           api->screen_height >= CLOCK_HEIGHT;
}

static void clock_format_time(char *text, uint8_t hour, uint8_t minute) {
    uint8_t hour12 = hour % 12;
    if (hour12 == 0) {
        hour12 = 12;
    }
    text[0] = (char)('0' + hour12 / 10);
    text[1] = (char)('0' + hour12 % 10);
    text[2] = ':';
    text[3] = (char)('0' + minute / 10);
    text[4] = (char)('0' + minute % 10);
    text[5] = ' ';
    text[6] = hour >= 12 ? 'P' : 'A';
    text[7] = 'M';
    text[8] = '\0';
}

static void clock_clear_screen(const mydos_user_api_t *api) {
    char blank[CLOCK_MAX_SCREEN_WIDTH + 1];
    for (int x = 0; x < api->screen_width; x++) {
        blank[x] = ' ';
    }
    blank[api->screen_width] = '\0';
    for (int y = 0; y < api->screen_height; y++) {
        api->print(blank, CLOCK_TEXT_COLOR, 0, y);
    }
}

static void clock_draw(const mydos_user_api_t *api, const char *text) {
    const int clock_width = CLOCK_TEXT_LENGTH * (CLOCK_WIDTH + 1);
    const int x = (api->screen_width - clock_width) / 2;
    const int y = (api->screen_height - CLOCK_HEIGHT) / 2;
    char line[CLOCK_TEXT_LENGTH * (CLOCK_WIDTH + 1) + 1];

    for (int row = 0; row < CLOCK_HEIGHT; row++) {
        int position = 0;
        for (int index = 0; index < CLOCK_TEXT_LENGTH; index++) {
            const char *pattern = clock_pattern_row(text[index], row);
            for (int column = 0; column < CLOCK_WIDTH; column++) {
                line[position++] = pattern[column];
            }
            line[position++] = ' ';
        }
        line[position] = '\0';
        api->print(line, CLOCK_COLOR, x, y + row);
    }
}

static int clock_argument_is(int argc, char **argv, const char *option) {
    if (argv == 0) {
        return 0;
    }
    for (int index = 1; index < argc; index++) {
        const char *left = argv[index];
        const char *right = option;
        while (*left != '\0' && *left == *right) {
            left++;
            right++;
        }
        if (*left == '\0' && *right == '\0') {
            return 1;
        }
    }
    return 0;
}

int main(int argc, char **argv, const mydos_user_api_t *api) {
    if (clock_argument_is(argc, argv, "-h") ||
        clock_argument_is(argc, argv, "--help")) {
        if (api == 0 || api->println == 0) {
            return 1;
        }
        api->println("Usage: dosclock [-1|--once] [-h|--help]", CLOCK_TEXT_COLOR);
        api->println("Show the RTC clock, press q or Esc to exit.", CLOCK_TEXT_COLOR);
        return 0;
    }
    if (!clock_api_valid(api)) {
        return 1;
    }

    int run_once = clock_argument_is(argc, argv, "-1") || clock_argument_is(argc, argv, "--once");
    char text[CLOCK_TEXT_LENGTH + 1];
    uint8_t hour;
    uint8_t minute;
    uint8_t second;

    if (!api->get_time(&hour, &minute, &second)) {
        api->println("dosclock: could not read the RTC.", 0x04);
        return 1;
    }
    clock_format_time(text, hour, minute);
    clock_clear_screen(api);
    clock_draw(api, text);
    if (run_once) {
        return 0;
    }

    for (;;) {
        int key = api->poll_key();
        if (key == 27 || key == 'q' || key == 'Q') {
            break;
        }

        if (!api->get_time(&hour, &minute, &second)) {
            clock_clear_screen(api);
            api->println("dosclock: could not read the RTC.", 0x04);
            return 1;
        }
        char updated_text[CLOCK_TEXT_LENGTH + 1];
        clock_format_time(updated_text, hour, minute);
        int changed = 0;
        for (int index = 0; index <= CLOCK_TEXT_LENGTH; index++) {
            if (updated_text[index] != text[index]) {
                changed = 1;
                break;
            }
        }
        if (changed) {
            for (int index = 0; index <= CLOCK_TEXT_LENGTH; index++) {
                text[index] = updated_text[index];
            }
            clock_draw(api, text);
        }
        __asm__ volatile ("pause");
    }

    clock_clear_screen(api);
    return 0;
}
