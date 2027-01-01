#include <cmd/cmd.h>

#define LABEL_MAX_LENGTH 11u

static int label_is_drive_path(const char *drive)
{
    return drive != 0 && drive[0] >= '0' && drive[0] <= '9' &&
           drive[1] == ':' && drive[2] == '\0' &&
           (BYTE)(drive[0] - '0') < FF_VOLUMES;
}

void cmd_chdrvlabel(char *args, int *cursor_y)
{
    char *input = args;
    char *drive = cmd_next_token(&input);
    if (!label_is_drive_path(drive))
    {
        println("Usage: chdrvlabel <drive>: [name]", RED, 0, cursor_y);
        return;
    }

    while (*input == ' ' || *input == '\t') input++;
    if (*input == '\0')
    {
        TCHAR current_label[32];
        FRESULT result = f_getlabel(drive, current_label, 0);
        if (result != FR_OK)
        {
            println("chdrvlabel: could not read drive label.", RED, 0, cursor_y);
            return;
        }
        if (current_label[0] == '\0')
        {
            println("chdrvlabel: no volume label is set.", LIGHT_GREY, 0, cursor_y);
            return;
        }

        print("chdrvlabel: ", LIGHT_GREY, 0, *cursor_y);
        println(current_label, WHITE, 12, cursor_y);
        return;
    }

    unsigned int name_length = (unsigned int)strlen(input);
    while (name_length > 0 && input[name_length - 1] == ' ')
    {
        input[--name_length] = '\0';
    }
    if (name_length > LABEL_MAX_LENGTH)
    {
        println("chdrvlabel: FAT volume labels can be at most 11 characters.",
                RED, 0, cursor_y);
        return;
    }

    char volume_label[LABEL_MAX_LENGTH + 3];
    volume_label[0] = drive[0];
    volume_label[1] = ':';
    memcpy(volume_label + 2, input, name_length + 1);

    FRESULT result = f_setlabel(volume_label);
    if (result != FR_OK)
    {
        println("chdrvlabel: could not set volume label.", RED, 0, cursor_y);
        return;
    }

    print("chdrvlabel: drive ", LIGHT_GREY, 0, *cursor_y);
    print(drive, LIGHT_CYAN, 18, *cursor_y);
    print(" is now named ", LIGHT_GREY, 20, *cursor_y);
    println(input, WHITE, 34, cursor_y);
}
