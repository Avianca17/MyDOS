#include <cmd/cmd.h>
// #include <mydos.h>

void cmd_ls(char *args, int *cursor_y) {
    while (*args == ' ') {
        args++;
    }

    if (strcmp(args, "*.txt") == 0) {
        FRESULT ro; // Return object
        DIR dir; // Directory object
        FILINFO fileinfo; // File information

        ro = f_findfirst(&dir, &fileinfo, ".", "*.txt");
        while (ro == FR_OK && fileinfo.fname[0]) {
            print(fileinfo.fname, WHITE, 0, *cursor_y); scrl(cursor_y);
            ro = f_findnext(&dir, &fileinfo);
        }
        f_closedir(&dir);
        return;
    }

    const char *list_path = args[0] == '\0' ? "." : args;
    FRESULT result = list_files(list_path, cursor_y);

    if (result != FR_OK) {
        print("ls: Could not list files.", RED, 0, *cursor_y);
        scrl(cursor_y);
    }
}
