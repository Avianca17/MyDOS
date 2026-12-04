#include <cmd/cmd.h>

void cmd_shbg(char *args, int *cursor_y) {
    (void)args;

    print_logo_at(0, *cursor_y);
    *cursor_y += 7;
    println("A small operating system built from scratch", WHITE, 0, cursor_y);
    *cursor_y +=52;
    scrl(cursor_y);
}
