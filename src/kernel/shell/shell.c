#include <mydos.h>
#include <cmd/cmd.h>
#include <shell/external.h>
#include <shell/prompt.h>
#include <shell/env.h>

#define SHELL_HISTORY_SIZE 16u
#define SHELL_COMPLETION_SIZE (VGA_MAX_WIDTH + 1u)

static char shell_history[SHELL_HISTORY_SIZE][VGA_MAX_WIDTH + 1];
static unsigned int shell_history_count;

static unsigned int shell_string_length(const char *text)
{
    unsigned int length = 0;
    while (text[length] != '\0') length++;
    return length;
}

static void shell_copy_line(char *destination, unsigned int capacity,
                            const char *source, unsigned int *length)
{
    unsigned int copied = 0;
    while (source[copied] != '\0' && copied + 1 < capacity)
    {
        destination[copied] = source[copied];
        copied++;
    }
    destination[copied] = '\0';
    *length = copied;
}

static void shell_history_add(const char *line)
{
    if (line[0] == '\0') return;
    if (shell_history_count > 0 &&
        strcmp(shell_history[shell_history_count - 1], line) == 0)
    {
        return;
    }
    if (shell_history_count == SHELL_HISTORY_SIZE)
    {
        for (unsigned int i = 1; i < SHELL_HISTORY_SIZE; i++)
        {
            memcpy(shell_history[i - 1], shell_history[i], VGA_MAX_WIDTH + 1);
        }
        shell_history_count--;
    }
    unsigned int length = 0;
    shell_copy_line(shell_history[shell_history_count], VGA_MAX_WIDTH + 1,
                    line, &length);
    shell_history_count++;
}

static void shell_redraw_line(const char *line, unsigned int length,
                              unsigned int old_length, unsigned int cursor_pos,
                              int prompt_width, int cursor_y)
{
    for (unsigned int i = 0; i < length; i++)
    {
        char character[2] = {line[i], '\0'};
        print(character, WHITE, prompt_width + (int)i, cursor_y);
    }
    for (unsigned int i = length; i < old_length; i++)
    {
        print(" ", WHITE, prompt_width + (int)i, cursor_y);
    }
    move_cursor(prompt_width + (int)cursor_pos, cursor_y);
}

static int shell_prefix_matches(const char *candidate, const char *prefix)
{
    while (*prefix != '\0')
    {
        char left = *candidate++;
        char right = *prefix++;
        if (left >= 'A' && left <= 'Z') left = (char)(left - 'A' + 'a');
        if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');
        if (left != right) return 0;
    }
    return 1;
}

static void shell_add_completion(const char *candidate, char *out,
                                 unsigned int capacity, unsigned int *matches)
{
    if (*matches == 0)
    {
        unsigned int i = 0;
        while (candidate[i] != '\0' && i + 1 < capacity)
        {
            out[i] = candidate[i];
            i++;
        }
        out[i] = '\0';
    }
    else
    {
        unsigned int i = 0;
        while (out[i] != '\0' && candidate[i] != '\0' && out[i] == candidate[i]) i++;
        out[i] = '\0';
    }
    (*matches)++;
}

static unsigned int shell_complete_path(const char *token, unsigned int token_length,
                                        char *out, unsigned int capacity,
                                        int *single_directory)
{
    char directory[128];
    char directory_prefix[128];
    unsigned int slash = token_length;
    for (unsigned int i = 0; i < token_length; i++)
    {
        if (token[i] == '/' || token[i] == '\\') slash = i;
    }

    unsigned int directory_length = 0;
    unsigned int prefix_length = 0;
    const char *name_prefix = token;
    if (slash < token_length)
    {
        prefix_length = slash + 1;
        directory_length = slash == 0 ? 1 : slash;
        if (directory_length >= sizeof(directory) || prefix_length >= sizeof(directory_prefix))
        {
            return 0;
        }
        memcpy(directory_prefix, token, prefix_length);
        directory_prefix[prefix_length] = '\0';
        memcpy(directory, token, directory_length);
        directory[directory_length] = '\0';
        name_prefix = token + prefix_length;
    }
    else
    {
        memcpy(directory, ".", 2);
        directory_prefix[0] = '\0';
    }

    DIR handle;
    if (f_opendir(&handle, directory) != FR_OK) return 0;

    char common[VGA_MAX_WIDTH + 1];
    common[0] = '\0';
    unsigned int matches = 0;
    int only_directory = 0;
    FILINFO info;
    while (f_readdir(&handle, &info) == FR_OK && info.fname[0] != '\0')
    {
        if (strcmp(info.fname, ".") == 0 || strcmp(info.fname, "..") == 0 ||
            !shell_prefix_matches(info.fname, name_prefix))
        {
            continue;
        }
        shell_add_completion(info.fname, common, sizeof(common), &matches);
        only_directory = (info.fattrib & AM_DIR) != 0;
    }
    f_closedir(&handle);
    if (matches == 0) return 0;

    unsigned int common_length = shell_string_length(common);
    if (prefix_length + common_length + 2 > capacity) return 0;
    memcpy(out, directory_prefix, prefix_length);
    memcpy(out + prefix_length, common, common_length);
    out[prefix_length + common_length] = '\0';
    *single_directory = 0;
    if (matches == 1)
    {
        *single_directory = only_directory ? 0 : 1;
        if (only_directory)
        {
            out[prefix_length + common_length] = '/';
            out[prefix_length + common_length + 1] = '\0';
        }
    }
    return matches;
}

static void shell_apply_completion(char *line, unsigned int *length,
                                   unsigned int *cursor_pos, unsigned int max_length,
                                   int prompt_width, int cursor_y)
{
    unsigned int token_start = *cursor_pos;
    while (token_start > 0 && line[token_start - 1] != ' ' && line[token_start - 1] != '\t')
    {
        token_start--;
    }
    unsigned int token_length = *cursor_pos - token_start;
    char replacement[SHELL_COMPLETION_SIZE];
    unsigned int matches = 0;
    int append_space = 0;

    if (token_start == 0)
    {
        char builtin[SHELL_COMPLETION_SIZE];
        char external[SHELL_COMPLETION_SIZE];
        unsigned int builtin_matches = cmd_complete(line, builtin, sizeof(builtin));
        unsigned int external_matches = shell_complete_external(line, external, sizeof(external));
        matches = builtin_matches + external_matches;
        if (builtin_matches == 0)
        {
            memcpy(replacement, external, shell_string_length(external) + 1);
        }
        else if (external_matches == 0)
        {
            memcpy(replacement, builtin, shell_string_length(builtin) + 1);
        }
        else
        {
            unsigned int i = 0;
            while (builtin[i] != '\0' && external[i] != '\0' && builtin[i] == external[i]) i++;
            memcpy(replacement, builtin, i);
            replacement[i] = '\0';
        }
        append_space = matches == 1;
    }
    else
    {
        matches = shell_complete_path(line + token_start, token_length,
                                      replacement, sizeof(replacement), &append_space);
    }
    if (matches == 0) return;

    unsigned int replacement_length = shell_string_length(replacement);
    unsigned int suffix_length = *length - *cursor_pos;
    unsigned int new_length = token_start + replacement_length + suffix_length;
    if (append_space && *cursor_pos == *length) new_length++;
    if (new_length > max_length) return;

    unsigned int old_length = *length;
    unsigned int append_completion_space = append_space && *cursor_pos == *length;
    unsigned int new_cursor = token_start + replacement_length;
    for (unsigned int i = suffix_length + 1; i > 0; i--)
    {
        line[new_cursor + append_completion_space + i - 1] = line[*cursor_pos + i - 1];
    }
    memcpy(line + token_start, replacement, replacement_length);
    *cursor_pos = new_cursor;
    if (append_completion_space)
    {
        line[(*cursor_pos)++] = ' ';
    }
    *length = new_length;
    line[*length] = '\0';
    shell_redraw_line(line, *length, old_length, *cursor_pos, prompt_width, cursor_y);
}

void shell_run(unsigned int mbi, int cursor_y)
{
    shell_env_load_config();

    char keyboard_layout[16];
    if (fs_read_text_file("/etc/keyboard", keyboard_layout, sizeof(keyboard_layout)) == FR_OK)
    {
        unsigned int length = (unsigned int)strlen(keyboard_layout);
        while (length > 0 && (keyboard_layout[length - 1] == '\n' || keyboard_layout[length - 1] == '\r'))
        {
            keyboard_layout[--length] = '\0';
        }
        keyboard_load_layout(keyboard_layout);
    }

    f_chdir("/");
    f_chdir("home");

    char motd[256];
    if (fs_read_text_file("/etc/motd", motd, sizeof(motd)) == FR_OK)
    {
        unsigned int length = (unsigned int)strlen(motd);
        while (length > 0 && (motd[length - 1] == '\n' || motd[length - 1] == '\r'))
        {
            motd[--length] = '\0';
        }
        if (motd[0] != '\0') println(motd, WHITE, 0, &cursor_y);
    }
    else
    {
        println("Welcome to MyDOS!", WHITE, 0, &cursor_y);
    }

    int cursor_x = 0;
    int prompt_width = shell_prompt_render(cursor_y, &cursor_x);
    int max_cmd_len = vga_screen_width() - prompt_width - 1;
    if (max_cmd_len > VGA_MAX_WIDTH) max_cmd_len = VGA_MAX_WIDTH;
    if (max_cmd_len < 0) max_cmd_len = 0;
    move_cursor(cursor_x, cursor_y);

    char cmd[VGA_MAX_WIDTH + 1] = {0};
    unsigned int cmd_len = 0;
    unsigned int cursor_pos = 0;
    unsigned int displayed_len = 0;
    char history_draft[VGA_MAX_WIDTH + 1] = {0};
    unsigned int history_index = shell_history_count;

    cmd_set_mbi(mbi);
    cmd_uptime_init();

    while (1)
    {
        int c = keyboard_getchar();
        if (c == 0) continue;

        if (c == '\b')
        {
            if (cursor_pos > 0)
            {
                for (unsigned int i = cursor_pos; i < cmd_len; i++) cmd[i - 1] = cmd[i];
                cmd_len--;
                cursor_pos--;
                shell_redraw_line(cmd, cmd_len, displayed_len, cursor_pos, prompt_width, cursor_y);
                displayed_len = cmd_len;
            }
        }
        else if (c == KEY_ARROW_LEFT)
        {
            if (cursor_pos > 0) cursor_pos--;
            move_cursor(prompt_width + (int)cursor_pos, cursor_y);
        }
        else if (c == KEY_ARROW_RIGHT)
        {
            if (cursor_pos < cmd_len) cursor_pos++;
            move_cursor(prompt_width + (int)cursor_pos, cursor_y);
        }
        else if (c == KEY_ARROW_UP)
        {
            if (shell_history_count > 0 && history_index > 0)
            {
                if (history_index == shell_history_count)
                {
                    memcpy(history_draft, cmd, cmd_len + 1);
                }
                history_index--;
                shell_copy_line(cmd, sizeof(cmd), shell_history[history_index], &cmd_len);
                cursor_pos = cmd_len;
                shell_redraw_line(cmd, cmd_len, displayed_len, cursor_pos, prompt_width, cursor_y);
                displayed_len = cmd_len;
            }
        }
        else if (c == KEY_ARROW_DOWN)
        {
            if (history_index < shell_history_count)
            {
                history_index++;
                const char *line = history_index == shell_history_count
                                       ? history_draft : shell_history[history_index];
                shell_copy_line(cmd, sizeof(cmd), line, &cmd_len);
                cursor_pos = cmd_len;
                shell_redraw_line(cmd, cmd_len, displayed_len, cursor_pos, prompt_width, cursor_y);
                displayed_len = cmd_len;
            }
        }
        else if (c == '\t')
        {
            shell_apply_completion(cmd, &cmd_len, &cursor_pos,
                                   (unsigned int)max_cmd_len, prompt_width, cursor_y);
            displayed_len = cmd_len;
        }
        else if (c == '\n' || c == '\r')
        {
            cmd[cmd_len] = '\0';
            shell_history_add(cmd);
            history_index = shell_history_count;

            char *args = "";
            for (unsigned int i = 0; cmd[i] != '\0'; i++)
            {
                if (cmd[i] == ' ')
                {
                    cmd[i] = '\0';
                    args = &cmd[i + 1];
                    break;
                }
            }

            scrl(&cursor_y);
            if (cmd[0] != '\0' &&
                !cmd_run(cmd, args, &cursor_y) &&
                !shell_run_external(cmd, args, &cursor_y))
            {
                println("trml: unknown command", RED, 0, &cursor_y);
            }

            cursor_x = 0;
            prompt_width = shell_prompt_render(cursor_y, &cursor_x);
            max_cmd_len = vga_screen_width() - prompt_width - 1;
            if (max_cmd_len > VGA_MAX_WIDTH) max_cmd_len = VGA_MAX_WIDTH;
            if (max_cmd_len < 0) max_cmd_len = 0;

            cmd_len = 0;
            cursor_pos = 0;
            displayed_len = 0;
            cmd[0] = '\0';
            history_index = shell_history_count;
            history_draft[0] = '\0';
            move_cursor(cursor_x, cursor_y);
        }
        else if (c >= ' ' && c != '\t' && cmd_len < (unsigned int)max_cmd_len)
        {
            for (unsigned int i = cmd_len; i > cursor_pos; i--) cmd[i] = cmd[i - 1];
            cmd[cursor_pos++] = (char)c;
            cmd_len++;
            cmd[cmd_len] = '\0';
            shell_redraw_line(cmd, cmd_len, displayed_len, cursor_pos, prompt_width, cursor_y);
            displayed_len = cmd_len;
            history_index = shell_history_count;
        }
    }
}
