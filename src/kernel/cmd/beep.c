#include <cmd/cmd.h>

void cmd_beep(char *args, int *cursor_y) {
    (void)args;

    pc_speaker_beep();
    println("BEEP! :)", GREEN, 0, cursor_y);
}
