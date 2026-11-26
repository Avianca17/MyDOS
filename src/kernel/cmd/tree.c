#include <cmd/cmd.h>

#define TREE_MAX_PATH 280
#define TREE_MAX_PREFIX (VGA_MAX_WIDTH + 1)
#define TREE_MAX_DEPTH 24

typedef struct {
    unsigned int directories;
    unsigned int files;
} tree_counter_t;

static void tree_join_path(char *out, unsigned int out_size, const char *directory, const char *name) {
    unsigned int position = 0;

    while (directory[position] != '\0' && position + 1 < out_size) {
        out[position] = directory[position];
        position++;
    }

    if (position > 0 && out[position - 1] != '/' &&
        out[position - 1] != ':' && position + 1 < out_size) {
        out[position++] = '/';
    }

    unsigned int name_position = 0;
    while (name[name_position] != '\0' && position + 1 < out_size) {
        out[position++] = name[name_position++];
    }
    out[position] = '\0';
}

static void tree_append_prefix(char *prefix, unsigned int prefix_size) {
    unsigned int position = strlen(prefix);
    const char continuation[] = "|   ";

    for (unsigned int i = 0;
         continuation[i] != '\0' && position + 1 < prefix_size;
         i++) {
        prefix[position++] = continuation[i];
    }
    prefix[position] = '\0';
}

static FRESULT tree_directory(const char *path, const char *prefix, int *cursor_y, int depth, tree_counter_t *counter) {
    DIR directory;
    FILINFO file_info;
    FRESULT result = f_opendir(&directory, path);
    if (result != FR_OK) {
        return result;
    }

    for (;;) {
        result = f_readdir(&directory, &file_info);
        if (result != FR_OK || file_info.fname[0] == '\0') {
            break;
        }

        if (file_info.fname[0] == '.' &&
            (file_info.fname[1] == '\0' ||
             (file_info.fname[1] == '.' && file_info.fname[2] == '\0'))) {
            continue;
        }

        int is_directory = (file_info.fattrib & AM_DIR) != 0;

        if (is_directory) {
            counter->directories++;
        } else {
            counter->files++;
        }

        char line[TREE_MAX_PATH];
        unsigned int position = 0;

        while (prefix[position] != '\0' && position + 1 < sizeof(line)) {
            line[position] = prefix[position];
            position++;
        }

        const char branch[] = "|-- ";
        for (unsigned int i = 0;
             branch[i] != '\0' && position + 1 < sizeof(line);
             i++) {
            line[position++] = branch[i];
        }

        unsigned int name_position = 0;
        while (file_info.fname[name_position] != '\0' &&
               position + 1 < sizeof(line)) {
            line[position++] = file_info.fname[name_position++];
        }
        line[position] = '\0';

        print(line,
              (file_info.fattrib & AM_DIR) != 0 ? GREEN : WHITE,
              0,
              *cursor_y);
        scrl(cursor_y);

        if ((file_info.fattrib & AM_DIR) != 0 && depth < TREE_MAX_DEPTH) {
            char child_path[TREE_MAX_PATH];
            char child_prefix[TREE_MAX_PREFIX];
            unsigned int prefix_position = 0;

            tree_join_path(child_path, sizeof(child_path), path,
                           file_info.fname);
            while (prefix[prefix_position] != '\0' &&
                   prefix_position + 1 < sizeof(child_prefix)) {
                child_prefix[prefix_position] = prefix[prefix_position];
                prefix_position++;
            }
            child_prefix[prefix_position] = '\0';
            tree_append_prefix(child_prefix, sizeof(child_prefix));

            result = tree_directory(child_path, child_prefix, cursor_y, depth + 1, counter);
            if (result != FR_OK) {
                break;
            }
        }
    }

    f_closedir(&directory);
    return result;
}

void cmd_tree(char *args, int *cursor_y) {
    const char *root = (args[0] != '\0') ? args : ".";

    DIR root_directory;
    FRESULT result = f_opendir(&root_directory, root);
    if (result == FR_OK) {
        f_closedir(&root_directory);
    } else {
        FILINFO info;
        FRESULT stat_result = f_stat(root, &info);
        if (stat_result == FR_OK && (info.fattrib & AM_DIR) == 0) {
            print("tree: Path is not a directory.", RED, 0, *cursor_y);
            scrl(cursor_y);
            return;
        }
        print("tree: Directory not found.", RED, 0, *cursor_y);
        scrl(cursor_y);
        return;
    }

    print(root, GREEN, 0, *cursor_y);
    scrl(cursor_y);

    tree_counter_t counter = {0, 0};
    char prefix[TREE_MAX_PREFIX] = "";
    result = tree_directory(root, prefix, cursor_y, 0, &counter);
    if (result != FR_OK) {
        print("tree: Could not read directory.", RED, 0, *cursor_y);
        scrl(cursor_y);
    } else {
        char directory_text[16];
        char file_text[16];

        append_uint(directory_text, counter.directories);
        append_uint(file_text, counter.files);

        int x = 0;
        print(directory_text, LIGHT_GREY, x, *cursor_y);
        x += strlen(directory_text);

        print(" directories, ", LIGHT_GREY, x, *cursor_y);
        x += strlen(" directories, ");

        print(file_text, LIGHT_GREY, x, *cursor_y);
        x += strlen(file_text);

        print(" files", LIGHT_GREY, x, *cursor_y);
        scrl(cursor_y);
    }
}