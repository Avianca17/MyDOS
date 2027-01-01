#include "help_helpers.h"

#define println(text, color, x, cursor) \ help_helpers_println((text), (color), (x), (cursor))
#define print(text, color, x, y) help_helpers_print((text), (color), (x), (y))
#define scrl(cursor) help_helpers_scroll((cursor))

static void show_help(char *args, int *cursor_y)
{
    if (args[0] == '\0')
    {
        help_row("+--------------------------------------------------------------------------+", BLUE, cursor_y);
        help_row("|                           MYDOS COMMAND CENTRE                           |", GREEN, cursor_y);
        help_row("+--------------------------------------------------------------------------+", BLUE, cursor_y);
        help_row("| Type help <cmd> for more details about the specified command.            |", WHITE, cursor_y);
        help_row("| [ SHELL ]                                                                |", YELLOW, cursor_y);
        help_row("|   help  clear  echo  change-theme  loadkeys  date  uptime  fetch         |", LIGHT_GREY, cursor_y);
        help_row("|   shlogo  beep  larry  set  sleep                                        |", LIGHT_GREY, cursor_y);
        help_row("| [ FILESYSTEM ]                                                           |", LIGHT_GREEN, cursor_y);
        help_row("|   mkdir  mkfile  ls  lsdrv  rm  cd  pwd  mkfat                           |", LIGHT_GREY, cursor_y);
        help_row("|   read  cp  mv  mk-mbr-part  tree  find  grep  chdrive  chdrvlabel       |", LIGHT_GREY, cursor_y);
        help_row("| [ SYSTEM / NET / PKG ]                                                   |", LIGHT_CYAN, cursor_y);
        help_row("|   dhcp  ping  rbt  shtdwn  kp  flint                                     |", LIGHT_GREY, cursor_y);
        help_row("+--------------------------------------------------------------------------+", BLUE, cursor_y);
        scrl(cursor_y);
        return;
    }

    if (!help_is_command(args))
    {
        help_unknown_command(args, cursor_y);
        return;
    }

    help_command_header(args, cursor_y);

    if (help_equal(args, "date"))
    {
        help_usage("date [-t|--time] [-d|--date] [-12|--12h]", cursor_y);
        help_description("Displays the real-time clock date and time.", cursor_y);
        help_description("-t or --time displays only the current time.", cursor_y);
        help_description("-d or --date displays only the current date.", cursor_y);
        help_description("-12 or --12h uses 12-hour AM/PM time.", cursor_y);
        help_example("date --time", cursor_y);
    }
    else if (help_equal(args, "echo"))
    {
        help_usage("echo [-c <color>|--color <color>] <text>", cursor_y);
        help_description("Prints text to the terminal.", cursor_y);
        help_description("Use -c or --color to choose a named color.", cursor_y);
        help_description("Supported colors include blue, green, cyan, red,", cursor_y);
        help_description("magenta, brown, grey, light colours, yellow and white.", cursor_y);
        help_description("Without a color option, the text is printed in white.", cursor_y);
        help_example("echo -c light_green Hello", cursor_y);
    }
    else if (help_equal(args, "set"))
    {
        help_usage("set [PS1[=prompt]|PATH[=dirs]]", cursor_y);
        help_description("Shows or changes the PS1 prompt and PATH variables.", cursor_y);
        help_description("PATH lists directories searched for user ELF binaries.", cursor_y);
        help_description("PS1 escapes: \\h host, \\u user, \\w path, \\W folder,", cursor_y);
        help_description("\\$ prompt. The export alias has the same behavior.", cursor_y);
        help_example("set PS1=\\h:\\w\\$ ", cursor_y);
    }
    else if (help_equal(args, "sleep"))
    {
        help_usage("sleep <seconds>", cursor_y);
        help_description("Pauses command processing for the specified seconds.", cursor_y);
        help_description("The duration must be a whole number of seconds.", cursor_y);
        help_description("The maximum supported duration is 4294967 seconds.", cursor_y);
        help_example("sleep 5", cursor_y);
    }
    else if (help_equal(args, "uptime"))
    {
        help_usage("uptime [-p|--pretty] [-s|--seconds]", cursor_y);
        help_description("Shows how long MyDOS has been running since boot.", cursor_y);
        help_description("-p or --pretty displays a readable duration.", cursor_y);
        help_description("-s or --seconds displays the total elapsed seconds.", cursor_y);
        help_example("uptime --pretty", cursor_y);
    }
    else if (help_equal(args, "clear"))
    {
        help_usage("clear [-dl|--draw-logo]", cursor_y);
        help_description("Clears the terminal and resets the cursor position.", cursor_y);
        help_description("-dl or --draw-logo redraws the MyDOS logo afterward.", cursor_y);
        help_description("The cls and Clear-Host names are aliases.", cursor_y);
        help_example("clear --draw-logo", cursor_y);
    }
    else if (help_equal(args, "shlogo"))
    {
        help_usage("shlogo", cursor_y);
        help_description("Displays the MyDOS logo without clearing the screen.", cursor_y);
        help_example("shlogo", cursor_y);
    }
    else if (help_equal(args, "rbt"))
    {
        help_usage("rbt", cursor_y);
        help_description("Restarts the computer through the keyboard controller.", cursor_y);
        help_description("Unsaved work is lost. reboot and Restart-Computer are aliases.", cursor_y);
        help_example("rbt", cursor_y);
    }
    else if (help_equal(args, "shtdwn"))
    {
        help_usage("shtdwn", cursor_y);
        help_description("Halts the CPU and prepares the machine to be powered off.", cursor_y);
        help_description("On hardware, hold the power button to complete shutdown.", cursor_y);
        help_description("poweroff and shutdown are aliases.", cursor_y);
        help_example("shtdwn", cursor_y);
    }
    else if (help_equal(args, "kp"))
    {
        help_usage("kp", cursor_y);
        help_description("Triggers a kernel panic for testing error handling.", cursor_y);
        help_description("The system stops and may require a reboot.", cursor_y);
        help_description("panic and kernel-panic are aliases.", cursor_y);
        help_example("kp", cursor_y);
    }
    else if (help_equal(args, "beep"))
    {
        help_usage("beep", cursor_y);
        help_description("Plays a short tone through the PC speaker.", cursor_y);
        help_description("Some virtual machines and computers do not support it.", cursor_y);
        help_example("beep", cursor_y);
    }
    else if (help_equal(args, "help"))
    {
        help_usage("help [command]", cursor_y);
        help_description("Without an argument, lists commands available in MyDOS.", cursor_y);
        help_description("With a command name, displays that command's manual page.", cursor_y);
        help_example("help date", cursor_y);
    }
    else if (help_equal(args, "change-theme"))
    {
        help_usage("change-theme <default|matrix|ocean|sunset>", cursor_y);
        help_description("Changes the terminal color theme for the current session.", cursor_y);
        help_description("Available themes are default, matrix, ocean and sunset.", cursor_y);
        help_example("change-theme matrix", cursor_y);
    }
    else if (help_equal(args, "loadkeys"))
    {
        help_usage("loadkeys <us|de|fr|status>", cursor_y);
        help_description("Loads a built-in keyboard layout for US, German or French.", cursor_y);
        help_description("Use status to report the currently active layout.", cursor_y);
        help_example("loadkeys de", cursor_y);
    }
    else if (help_equal(args, "dhcp"))
    {
        help_usage("dhcp [renew|status]", cursor_y);
        help_description("Requests an IPv4 lease from a DHCP server.", cursor_y);
        help_description("renew requests a new lease; status prints current network data.", cursor_y);
        help_description("Supports Intel e1000 and Realtek RTL8139/8129 NICs.", cursor_y);
        help_description("dhcpcd is an alias.", cursor_y);
        help_example("dhcp status", cursor_y);
    }
    else if (help_equal(args, "ping"))
    {
        help_usage("ping <ipv4-address> [count]", cursor_y);
        help_description("Sends ICMP echo requests to an IPv4 address.", cursor_y);
        help_description("Reports reply times and packet loss.", cursor_y);
        help_description("Run dhcp first so MyDOS has an address and gateway.", cursor_y);
        help_description("count limits the number of requests; it defaults to four.", cursor_y);
        help_example("ping 1.1.1.1 4", cursor_y);
    }
    else if (help_equal(args, "flint"))
    {
        help_usage("flint <sync|search|info|install|uninstall|fetch|source>", cursor_y);
        help_description("Manages packages from a plain-HTTP GPKG repository.", cursor_y);
        help_description("sync refreshes metadata; search, info and install manage packages.", cursor_y);
        help_description("fetch downloads a package and source shows repository details.", cursor_y);
        help_description("Run flint sync before searching or installing.", cursor_y);
        help_example("flint sync", cursor_y);
    }
    else if (help_equal(args, "fetch"))
    {
        help_usage("fetch", cursor_y);
        help_description("Displays a compact summary of MyDOS system information.", cursor_y);
        help_description("The output includes the OS, hardware and runtime details.", cursor_y);
        help_example("fetch", cursor_y);
    }
    else if (help_equal(args, "mkfile"))
    {
        help_usage("mkfile [FILENAME.EXTENSION]", cursor_y);
        help_description("Creates a file in the current working directory.", cursor_y);
        help_description("The filename should include an extension when one is needed.", cursor_y);
        help_description("New-File and touch are aliases.", cursor_y);
        help_example("mkfile notes.txt", cursor_y);
    }
    else if (help_equal(args, "cp"))
    {
        help_usage("cp [-r|--recursive] <source> <destination>", cursor_y);
        help_description("Copies a file or directory to a new location.", cursor_y);
        help_description("Use -r or --recursive to copy a directory tree.", cursor_y);
        help_description("Existing destination files are never overwritten.", cursor_y);
        help_description("copy and Copy-Item are aliases.", cursor_y);
        help_example("cp -r docs backup", cursor_y);
    }
    else if (help_equal(args, "mv"))
    {
        help_usage("mv <source> <destination>", cursor_y);
        help_description("Moves a file or directory to another location.", cursor_y);
        help_description("It can also rename an item when the destination is a new name.", cursor_y);
        help_description("move and Move-Item are aliases.", cursor_y);
        help_example("mv old.txt new.txt", cursor_y);
    }
    else if (help_equal(args, "ls"))
    {
        help_usage("ls [PATH]", cursor_y);
        help_description("Lists files and directories in the current directory.", cursor_y);
        help_description("Provide PATH to inspect a different directory.", cursor_y);
        help_description("Get-ChildItem and dir are aliases.", cursor_y);
        help_example("ls /usr/bin", cursor_y);
    }
    else if (help_equal(args, "tree"))
    {
        help_usage("tree [PATH]", cursor_y);
        help_description("Displays the directory hierarchy below a path.", cursor_y);
        help_description("Without PATH, it starts from the current working directory.", cursor_y);
        help_example("tree /usr", cursor_y);
    }
    else if (help_equal(args, "find"))
    {
        help_usage("find <name-part> [directory]", cursor_y);
        help_description("Recursively lists files and directories whose names", cursor_y);
        help_description("contain the search text. Matching ignores letter case.", cursor_y);
        help_description("Without a directory, search starts in the current folder.", cursor_y);
        help_example("find config /etc", cursor_y);
    }
    else if (help_equal(args, "grep"))
    {
        help_usage("grep <text> <file>", cursor_y);
        help_description("Prints lines in a file that contain the search text.", cursor_y);
        help_description("Matching ignores letter case; text and path cannot contain spaces.", cursor_y);
        help_example("grep error /var/log/system.log", cursor_y);
    }
    else if (help_equal(args, "lsdrv"))
    {
        help_usage("lsdrv", cursor_y);
        help_description("Lists available drives and their MBR partitions.", cursor_y);
        help_description("Use the reported drive numbers with disk commands.", cursor_y);
        help_description("lsblk and Get-Drive are aliases.", cursor_y);
        help_example("lsdrv", cursor_y);
    }
    else if (help_equal(args, "chdrvlabel"))
    {
        help_usage("chdrvlabel <drive>: [name]", cursor_y);
        help_description("Shows a drive's volume label, or sets a new one.", cursor_y);
        help_description("FAT volume labels can be up to 11 characters.", cursor_y);
        help_example("chdrvlabel 0: MYDOS", cursor_y);
    }
    else if (help_equal(args, "mkdir"))
    {
        help_usage("mkdir [DIRNAME]", cursor_y);
        help_description("Creates a directory in the current working directory.", cursor_y);
        help_description("The directory name can include a path when supported.", cursor_y);
        help_description("New-Directory and md are aliases.", cursor_y);
        help_example("mkdir projects", cursor_y);
    }
    else if (help_equal(args, "rm"))
    {
        help_usage("rm [/PATH/TO/FILE] or  [-r /PATH/TO/DIRECTORY]", cursor_y);
        help_description("Permanently deletes a file or directory.", cursor_y);
        help_description("Use -r to remove a directory and everything inside it.", cursor_y);
        help_description("Deleted items cannot be recovered. remove and Remove-Item are aliases.", cursor_y);
        help_example("rm -r old-project", cursor_y);
    }
    else if (help_equal(args, "cd"))
    {
        help_usage("cd /PATH/TO/DIRECTORY", cursor_y);
        help_description("Changes the current working directory.", cursor_y);
        help_description("Relative paths start from the current directory.", cursor_y);
        help_description("Set-Location is an alias.", cursor_y);
        help_example("cd /usr/bin", cursor_y);
    }
    else if (help_equal(args, "read"))
    {
        help_usage("read <filename>", cursor_y);
        help_description("Displays the contents of a text file.", cursor_y);
        help_description("The filename may be relative to the current directory or absolute.", cursor_y);
        help_description("cat and Get-Content are aliases.", cursor_y);
        help_example("read notes.txt", cursor_y);
    }
    else if (help_equal(args, "pwd"))
    {
        help_usage("pwd", cursor_y);
        help_description("Prints the absolute path of the current working directory.", cursor_y);
        help_example("pwd", cursor_y);
    }
    else if (help_equal(args, "mkfat"))
    {
        help_usage("mkfat -f <12|16|32> <drive>:/", cursor_y);
        help_description("Formats a selected drive with FAT12, FAT16 or FAT32.", cursor_y);
        help_description("The operation erases existing filesystem data.", cursor_y);
        help_description("mkfs is an alias.", cursor_y);
        help_example("mkfat -f 32 0:/", cursor_y);
    }
    else if (help_equal(args, "mk-mbr-part"))
    {
        help_usage("mk-mbr-part <drive_number>:/", cursor_y);
        help_description("Creates an MBR partition on the selected drive.", cursor_y);
        help_description("This is useful when preparing a disk for MyDOS.", cursor_y);
        help_description("The operation modifies the disk partition table.", cursor_y);
        help_description("mk-mbr is an alias.", cursor_y);
        help_example("mk-mbr-part 0:/", cursor_y);
    }
    else if (help_equal(args, "larry"))
    {
        help_usage("larry", cursor_y);
        help_description("emerge --moo", cursor_y);
        help_example("larry", cursor_y);
    }
    else if (help_equal(args, "chdrive"))
    {
        help_usage("chdrive <drive_number>:[optional: path]", cursor_y);
        help_description("Changes the current working drive (and optionally the directory).", cursor_y);
        help_description("The drive number must be a valid volume with a readable filesystem.", cursor_y);
        help_example("chdrive 1:/docs", cursor_y);
    }

    scrl(cursor_y);
}

int main(int argc, char **argv, const mydos_user_api_t *api)
{
    if (api == 0 || api->version < 3 || api->println == 0 ||
        api->print == 0 || api->scroll == 0 || api->cursor_y == 0)
    {
        return 1;
    }

    help_helpers_init(api);
    char *args = argc > 1 ? argv[1] : "";
    show_help(args, api->cursor_y);
    return 0;
}
