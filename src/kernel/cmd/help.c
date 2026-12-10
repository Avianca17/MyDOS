#include <cmd/cmd.h>

static void help_row(const char *text, unsigned char color, int *cursor_y)
{
    println(text, color, 2, cursor_y);
}

static void help_command_header(const char *command, int *cursor_y)
{
    help_row("============================================================", BLUE, cursor_y);
    help_row("                   MYDOS / COMMAND MANUAL", GREEN, cursor_y);
    help_row("------------------------------------------------------------", BLUE, cursor_y);
    print("  COMMAND  ", LIGHT_CYAN, 2, *cursor_y);
    println(command, YELLOW, 13, cursor_y);
    help_row("------------------------------------------------------------", BLUE, cursor_y);
}

void cmd_help(char *args, int *cursor_y)
{
    if (args[0] != '\0')
    {
        help_command_header(args, cursor_y);
    }

    if (args[0] == '\0')
    {
        help_row("+--------------------------------------------------------------------------+", BLUE, cursor_y);
        help_row("|                           MYDOS COMMAND CENTRE                           |", GREEN, cursor_y);
        help_row("+--------------------------------------------------------------------------+", BLUE, cursor_y);
        help_row("| Want to know what a command does? Just type help <cmd>!                  |", WHITE, cursor_y);
        help_row("| [ SHELL ]                                                                |", YELLOW, cursor_y);
        help_row("|   help            clear           echo           change-theme            |", LIGHT_GREY, cursor_y);
        help_row("|   loadkeys        date            uptime         fetch                   |", LIGHT_GREY, cursor_y);
        help_row("|   shlogo          beep            larry          set                     |", LIGHT_GREY, cursor_y);
        help_row("| [ PACKAGES ]                                                             |", MAGENTA, cursor_y);
        help_row("|  flint                                                                   |", LIGHT_GREY, cursor_y);
        help_row("| [ NETWORK ]                                                              |", LIGHT_CYAN, cursor_y);
        help_row("|   dhcp            ping                                                   |", LIGHT_GREY, cursor_y);
        help_row("| [ POWER ]                                                                |", LIGHT_CYAN, cursor_y);
        help_row("|   rbt             shtdwn          kp                                     |", LIGHT_GREY, cursor_y);
        help_row("| [ FILESYSTEM ]                                                           |", LIGHT_GREEN, cursor_y);
        help_row("|   mkdir           mkfile          ls             lsdrv                   |", LIGHT_GREY, cursor_y);
        help_row("|   rm              cd              pwd            mkfat                   |", LIGHT_GREY, cursor_y);
        help_row("|   read            cp              mv             mk-mbr-part             |", LIGHT_GREY, cursor_y);
        help_row("|   tree                                                                   |", LIGHT_GREY, cursor_y);
        help_row("| [ PROGRAMS ]                                                             |", RED, cursor_y);
        help_row("|   doom                                                                   |", LIGHT_GREY, cursor_y);
        help_row("+--------------------------------------------------------------------------+", BLUE, cursor_y);
    }
    else if (strcmp(args, "date") == 0)
    {
        println("Usage: date [-t|--time] [-d|--date] [-12|--12h]", WHITE, 0, cursor_y);
        println("Display RTC date and time.", LIGHT_GREY, 0, cursor_y);
        println("The flag '-t' or '--time' displays only the time.", LIGHT_GREY, 0, cursor_y);
        println("The flag '-d' or '--date' displays only the date.", LIGHT_GREY, 0, cursor_y);
        print("The flag '-12' or '--12h' displays the time in 12-hour AM/PM format.",
              LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "echo") == 0)
    {
        println("Usage: echo [-c <color>|--color <color>] <text>", WHITE, 0, cursor_y);
        println("Colors: blue, green, cyan, red, magenta, brown, light_grey, ", LIGHT_GREY, 0, cursor_y);
        println("dark_grey, light_blue, light_green, light_cyan, light_red, light_magenta,", LIGHT_GREY, 0, cursor_y);
        println("yellow, white", LIGHT_GREY, 0, cursor_y);
        print("Print text in a specified color. If no color is specified, white is used.",
              LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "set") == 0)
    {
        println("Usage: set [PS1[=prompt]|PATH[=dirs]]", WHITE, 0, cursor_y);
        println("Alias: export", WHITE, 0, cursor_y);
        println("Shows or changes PS1 and PATH. PATH locates user ELF binaries.", LIGHT_GREY, 0, cursor_y);
        println("PS1 escapes: \\h host, \\u user, \\w path, \\W folder, \\$ prompt.", LIGHT_GREY, 0, cursor_y);
        print("Example: set PS1=\\h:\\w\\$ ", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "uptime") == 0)
    {
        println("Usage: uptime [-p|--pretty] [-s|--seconds]", WHITE, 0, cursor_y);
        println("Shows elapsed time since boot.", LIGHT_GREY, 0, cursor_y);
        println("The flag '-p' or '--pretty' shows the elapsed time in a more human-readable format.", LIGHT_GREY, 0, cursor_y);
        print("The flag '-s' or '--seconds' shows the elapsed time in seconds.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "clear") == 0)
    {
        println("Usage: clear [-dl|--draw-logo]", WHITE, 0, cursor_y);
        println("Aliases: cls, Clear-Host", WHITE, 0, cursor_y);
        println("Clear screen and reset cursor.", LIGHT_GREY, 0, cursor_y);
        print("The flag mentioned above clears the screen and redraws the logo.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "shlogo") == 0)
    {
        println("Usage: shlogo", WHITE, 0, cursor_y);
        print("Display the MyDOS logo.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "rbt") == 0)
    {
        println("Usage: rbt", WHITE, 0, cursor_y);
        println("Aliases: reboot, Restart-Computer", WHITE, 0, cursor_y);
        print("Reboot computer via keyboard controller.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "shtdwn") == 0)
    {
        println("Usage: shtdwn", WHITE, 0, cursor_y);
        println("Aliases: poweroff, shutdown", WHITE, 0, cursor_y);
        print("Halts the CPU. Hold the power button to shut down your machine.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "kp") == 0)
    {
        println("Usage: kp", WHITE, 0, cursor_y);
        println("Aliases: panic, kernel-panic", WHITE, 0, cursor_y);
        print("Triggers a kernel panic for testing.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "beep") == 0)
    {
        println("Usage: beep", WHITE, 0, cursor_y);
        print("Play a short tone (This won't work on a lot of VM's/PC's).",
              LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "help") == 0)
    {
        println("Usage: help [optional: command]", WHITE, 0, cursor_y);
        print("Show help for all commands or a specific command.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "change-theme") == 0)
    {
        println("Usage: change-theme <default|matrix|ocean|sunset>", WHITE, 0, cursor_y);
        print("Changes the color theme.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "loadkeys") == 0)
    {
        println("Usage: loadkeys <us|de|fr|status>", WHITE, 0, cursor_y);
        print("Loads a built-in keyboard layout or reports the active layout.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "dhcp") == 0)
    {
        println("Usage: dhcp [renew|status]", WHITE, 0, cursor_y);
        println("Aliases: dhcpcd", WHITE, 0, cursor_y);
        println("Requests an IPv4 lease from a DHCP server.", LIGHT_GREY, 0, cursor_y);
        print("Supported NICs: Intel e1000 and Realtek RTL8139/8129.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "ping") == 0)
    {
        println("Usage: ping <ipv4-address> [count]", WHITE, 0, cursor_y);
        println("Sends ICMP echo requests and reports replies.", LIGHT_GREY, 0, cursor_y);
        println("Run 'dhcp' first so MyDOS has an IP address and gateway.", LIGHT_GREY, 0, cursor_y);
        print("Example: ping 1.1.1.1", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "flint") == 0)
    {
        println("Usage: flint <sync|search|info|install|uninstall|fetch|source>", WHITE, 0, cursor_y);
        println("Package manager for your plain-HTTP GPKG repository.", LIGHT_GREY, 0, cursor_y);
        println("Run 'flint sync' before searching, installing, or uninstalling.", LIGHT_GREY, 0, cursor_y);
        print("Run 'flint help' for command details.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "fetch") == 0)
    {
        println("Usage: fetch", WHITE, 0, cursor_y);
        print("Basically fastfetch on Linux/Windows/macOS/BSD, but for MyDOS.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "mkfile") == 0)
    {
        println("Usage: mkfile [FILENAME.EXTENSION]", WHITE, 0, cursor_y);
        println("Aliases: New-File, touch", WHITE, 0, cursor_y);
        print("Creates a file with the name you chose in the current working directory.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "cp") == 0)
    {
        println("Usage: cp [-r|--recursive] <source> <destination>", WHITE, 0, cursor_y);
        println("Aliases: copy, Copy-Item", WHITE, 0, cursor_y);
        print("Copies files and folders to new location, it never overwrites.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "mv") == 0)
    {
        println("Usage: mv <source> <destination>", WHITE, 0, cursor_y);
        println("Aliases: move, Move-Item", WHITE, 0, cursor_y);
        print("Moves or renames a file or directory.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "ls") == 0)
    {
        println("Usage: ls [PATH]", WHITE, 0, cursor_y);
        println("Aliases: Get-ChildItem, dir", WHITE, 0, cursor_y);
        print("Lists files in the current directory or a specific path.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "tree") == 0)
    {
        println("Usage: tree [PATH]", WHITE, 0, cursor_y);
        print("Displays the directory structure below the current directory or a specific path.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "lsdrv") == 0)
    {
        println("Usage: lsdrv", WHITE, 0, cursor_y);
        println("Aliases: lsblk, Get-Drive", WHITE, 0, cursor_y);
        print("Lists available drives and their MBR partitions.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "mkdir") == 0)
    {
        println("Usage: mkdir [DIRNAME]", WHITE, 0, cursor_y);
        println("Aliases: New-Directory, md", WHITE, 0, cursor_y);
        print("Creates a folder with the name you chose in the current working directory.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "rm") == 0)
    {
        println("Usage: rm [/PATH/TO/FILE] or  [-r /PATH/TO/DIRECTORY]", WHITE, 0, cursor_y);
        println("Aliases: remove, Remove-Item", WHITE, 0, cursor_y);
        print("Permanently deletes a file or directory.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "cd") == 0)
    {
        println("Usage: cd /PATH/TO/DIRECTORY", WHITE, 0, cursor_y);
        println("Aliases: Set-Location", WHITE, 0, cursor_y);
        print("Changes the current working directory to your specified one.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "read") == 0)
    {
        println("Usage: read <filename>", WHITE, 0, cursor_y);
        println("Aliases: cat, Get-Content", WHITE, 0, cursor_y);
        print("Displays the contents of a file.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "pwd") == 0)
    {
        println("Usage: pwd", WHITE, 0, cursor_y);
        print("Prints the current working directory.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "mkfat") == 0)
    {
        println("Usage: mkfat -f <12|16|32> <drive>:/", WHITE, 0, cursor_y);
        println("Alias: mkfs", WHITE, 0, cursor_y);
        print("Formats the selected disk to the specified FAT version.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "mk-mbr-part") == 0)
    {
        println("Usage: mk-mbr-part <drive_number>:/", WHITE, 0, cursor_y);
        println("Alias: mk-mbr", WHITE, 0, cursor_y);
        print("Creates a Master Boot Record (MBR) partition on the specified drive. Useful for installing MyDOS on a disk.", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "doom") == 0)
    {
        println("Usage: doom [options] [wad]", WHITE, 0, cursor_y);
        println("Runs DOOM from the current drive. Place DOOM1.WAD in the root directory.", LIGHT_GREY, 0, cursor_y);
        print("Options are passed to DOOM (for example: doom -iwad DOOM1.WAD).", LIGHT_GREY, 0, *cursor_y);
    }
    else if (strcmp(args, "larry") == 0)
    {
        println("Larry", WHITE, 0, cursor_y);
        print("how it feels to run emerge --moo", LIGHT_GREY, 0, *cursor_y);
    }
    else
    {
        print("help: unknown command, please try again", RED, 0, *cursor_y);
    }

    scrl(cursor_y);
}
