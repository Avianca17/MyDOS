#include <ff.h>
#include <mydos.h>

static void chdrive_invalid(int *cursor_y)
{
    println("chdrive: invalid or unavailable drive; select one from this list:", RED, 0, cursor_y);
    list_drives(cursor_y);
}

void cmd_chdrive(char *args, int *cursor_y)
{
    // Prints usage if no args were given
    if (args == NULL || *args == '\0')
    {
        println("Usage: chdrive <drive_number>:[path]", RED, 0, cursor_y);
        return;
    }

    // Checks that the input starts with a digit and a colon (e.g. "0:")
    if (args[0] < '0' || args[0] > '9' || args[1] != ':')
    {
        chdrive_invalid(cursor_y);
        return;
    }

    // Checks that the drive number is within the valid volume range
    if ((BYTE)(args[0] - '0') >= FF_VOLUMES)
    {
        chdrive_invalid(cursor_y);
        return;
    }

    // Verifies the drive actually has a readable filesystem, since f_chdrive doesn't check this
    DWORD free_clusters;
    FATFS *filesystem;
    FRESULT result = f_getfree(args, &free_clusters, &filesystem);
    if (result != FR_OK)
    {
        chdrive_invalid(cursor_y);
        return;
    }

    // Changes directory first if a path was included after the colon
    if (args[2] != '\0')
    {
        result = f_chdir(args);
        if (result != FR_OK)
        {
            println("chdrive: directory not found on that drive", RED, 0, cursor_y);
            return;
        }
    }

    // Switches the active drive
    result = f_chdrive(args);
    if (result != FR_OK)
    {
        chdrive_invalid(cursor_y);
        return;
    }
}