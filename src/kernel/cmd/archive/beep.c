#include <cmd/cmd.h>

void cmd_beep(char *args, int *cursor_y)
{
    (void)args;
    (void)cursor_y;

    pc_speaker_beep();
}
