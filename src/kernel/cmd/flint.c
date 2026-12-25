#include <mydos.h>
#include <cmd/cmd.h>
#include <ff.h>
#include <net/net.h>
#include <pkg/pkg.h>

// Read package records from the index.
#ifndef FLINT_INDEX_URL
#define FLINT_INDEX_URL "http://mydos-pkgs.duckdns.org/packages.txt"
#endif
#define FLINT_INDEX_PATH "/flint/packages.txt"
#define FLINT_PKG_DIR "/flint/packages"
#define FLINT_LINE_MAX 320
#define FLINT_NAME_MAX 64
#define FLINT_VERSION_MAX 64
#define FLINT_URL_MAX 224
#define FLINT_ARCHIVE_PATH_MAX 96

typedef struct flint_package
{
    char name[FLINT_NAME_MAX];
    char version[FLINT_VERSION_MAX];
    char category[FLINT_NAME_MAX];
    char url[FLINT_URL_MAX];
} flint_package_t;

// Compare text without case.
static int flint_lower(int character)
{
    if (character >= 'A' && character <= 'Z')
    {
        return character + ('a' - 'A');
    }
    return character;
}

// Find text inside another string.
static int flint_contains(const char *text, const char *needle)
{
    if (*needle == '\0')
    {
        return 1;
    }
    while (*text != '\0')
    {
        const char *candidate = text;
        const char *search = needle;
        while (*candidate != '\0' && *search != '\0' &&
               flint_lower((unsigned char)*candidate) ==
                   flint_lower((unsigned char)*search))
        {
            candidate++;
            search++;
        }
        if (*search == '\0')
        {
            return 1;
        }
        text++;
    }
    return 0;
}

// Match a fully qualified category/name query.
static int flint_matches_path(const flint_package_t *package, const char *query)
{
    const char *query_part = query;
    const char *category = package->category;
    if (*category == '\0')
    {
        return 0;
    }
    while (*category != '\0' && *query_part != '\0' &&
           *query_part != '/' && *category == *query_part)
    {
        category++;
        query_part++;
    }
    if (*category != '\0' || *query_part++ != '/')
    {
        return 0;
    }
    return strcmp(package->name, query_part) == 0;
}

// Read one field.
static int flint_field(char **input, char *out, uint32_t capacity)
{
    while (**input == ' ' || **input == '\t')
    {
        (*input)++;
    }
    if (**input == '\0')
    {
        return 0;
    }

    uint32_t position = 0;
    int overflow = 0;
    while (**input != '\0' && **input != ' ' && **input != '\t')
    {
        if (position + 1 < capacity)
        {
            out[position++] = **input;
        }
        else
        {
            overflow = 1;
        }
        (*input)++;
    }
    out[position] = '\0';
    return overflow ? -1 : 1;
}

// Check package names.
static int flint_valid_name(const char *name)
{
    if (*name == '\0' || strlen(name) >= FLINT_NAME_MAX ||
        strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
    {
        return 0;
    }
    for (const char *character = name; *character != '\0'; character++)
    {
        if (!((*character >= 'a' && *character <= 'z') ||
              (*character >= 'A' && *character <= 'Z') ||
              (*character >= '0' && *character <= '9') ||
              *character == '-' || *character == '_' || *character == '+' ||
              *character == '.'))
        {
            return 0;
        }
    }
    return 1;
}

// Parse one package record.
static int flint_parse_package(char *line, flint_package_t *package)
{
    char *input = line;
    while (*input == ' ' || *input == '\t')
    {
        input++;
    }
    if (*input == '\0' || *input == '#')
    {
        return 0;
    }

    if (flint_field(&input, package->name, sizeof(package->name)) != 1 ||
        flint_field(&input, package->version, sizeof(package->version)) != 1)
    {
        return -1;
    }

    // Accept both the original name/version/URL format and the new
    // name/version/category/URL format.
    char third[FLINT_URL_MAX];
    if (flint_field(&input, third, sizeof(third)) != 1)
    {
        return -1;
    }
    package->category[0] = '\0';
    if (strncmp(third, "http://", 7) == 0)
    {
        memcpy(package->url, third, strlen(third) + 1);
    }
    else
    {
        if (strlen(third) >= sizeof(package->category) ||
            flint_field(&input, package->url, sizeof(package->url)) != 1)
        {
            return -1;
        }
        memcpy(package->category, third, strlen(third) + 1);
    }
    while (*input == ' ' || *input == '\t')
    {
        input++;
    }
    if ((*input != '\0' && *input != '#') ||
        !flint_valid_name(package->name) ||
        strncmp(package->url, "http://", 7) != 0)
    {
        return -1;
    }
    return 1;
}

// Print a line and scroll.
static void flint_line(const char *text, unsigned char color, int *cursor_y)
{
    println(text, color, 0, cursor_y);
}

// Create Flint directories.
static int flint_ensure_dirs(void)
{
    FRESULT result = f_mkdir("/flint");
    if (result != FR_OK && result != FR_EXIST)
    {
        return 0;
    }
    result = f_mkdir(FLINT_PKG_DIR);
    return result == FR_OK || result == FR_EXIST;
}

// Read one index line.
static int flint_read_line(FIL *file, char *out, uint32_t capacity)
{
    uint32_t position = 0;
    int overflow = 0;
    BYTE character;
    UINT read = 0;

    for (;;)
    {
        FRESULT result = f_read(file, &character, 1, &read);
        if (result != FR_OK)
        {
            return -1;
        }
        if (read == 0)
        {
            if (position == 0 && !overflow)
            {
                return 0;
            }
            break;
        }
        if (character == '\r')
        {
            continue;
        }
        if (character == '\n')
        {
            break;
        }
        if (position + 1 < capacity)
        {
            out[position++] = (char)character;
        }
        else
        {
            overflow = 1;
        }
    }
    out[position] = '\0';
    return overflow ? -1 : 1;
}

// Open the cached index.
static int flint_open_index(FIL *file, int *cursor_y)
{
    if (f_open(file, FLINT_INDEX_PATH, FA_READ) != FR_OK)
    {
        flint_line("flint: no cached index! run 'flint sync' first", WHITE, cursor_y);
        return 0;
    }
    return 1;
}

// Show Flint commands.
static void flint_help(int *cursor_y)
{
    flint_line("Welcome to the Package Manager for MyDOS, Flint!", LIGHT_BLUE, cursor_y);
    flint_line("To help you get started, here are some commands you'll need:", CYAN, cursor_y);
    scrl(cursor_y);
    flint_line("flint <command> [arguments]", WHITE, cursor_y);
    flint_line("      sync                    download your package index", LIGHT_GREY, cursor_y);
    flint_line("      search    <term>        search cached package names", LIGHT_GREY, cursor_y);
    flint_line("      info      <name>        show package metadata", LIGHT_GREY, cursor_y);
    flint_line("      install   <name>        download and install a package", LIGHT_GREY, cursor_y);
    flint_line("      uninstall <name>        remove an installed package", LIGHT_GREY, cursor_y);
    flint_line("      fetch   <url> <dest>    download any plain HTTP URL", LIGHT_GREY, cursor_y);
    flint_line("      source                  show package source URL", LIGHT_GREY, cursor_y);
    flint_line("      pkg-clean               wipe remaining package archives", LIGHT_GREY, cursor_y);
    flint_line("Package executables are installed in /usr/bin.", WHITE, cursor_y);
}

// Download the package index.
static void flint_sync(int *cursor_y)
{
    if (!flint_ensure_dirs())
    {
        flint_line("flint: could not create package directory", RED, cursor_y);
        return;
    }
    flint_line("flint: syncing package index...", WHITE, cursor_y);
    if (net_http_get_file(FLINT_INDEX_URL, FLINT_INDEX_PATH, cursor_y))
    {
        flint_line("flint: index saved to /flint/packages.txt", WHITE, cursor_y);
    }
    else
    {
        flint_line("flint: sync failed, maybe you don't have an internet connection or the server is down?", RED, cursor_y);
    }
}

// Show the index URL.
static void flint_source(int *cursor_y)
{
    flint_line(FLINT_INDEX_URL, WHITE, cursor_y);
}

// Download a URL.
static void flint_fetch(char **input, int *cursor_y)
{
    char *url = cmd_next_token(input);
    char *destination = cmd_next_token(input);
    if (url == 0 || destination == 0)
    {
        flint_line("Usage: flint fetch <url> <dest>", WHITE, cursor_y);
        return;
    }
    flint_line("flint: downloading...", WHITE, cursor_y);
    if (net_http_get_file(url, destination, cursor_y))
    {
        flint_line("flint: download complete", WHITE, cursor_y);
    }
    else
    {
        flint_line("flint: download failed, maybe you don't have an internet connection?", RED, cursor_y);
    }
}

// Search package names.
static void flint_search(const char *term, int *cursor_y)
{
    FIL file;
    if (!flint_open_index(&file, cursor_y))
    {
        return;
    }

    char line[FLINT_LINE_MAX];
    int shown = 0;
    flint_line("found matches:", WHITE, cursor_y);
    for (;;)
    {
        int read_result = flint_read_line(&file, line, sizeof(line));
        if (read_result == 0)
        {
            break;
        }
        if (read_result < 0)
        {
            f_close(&file);
            flint_line("flint: invalid or unreadable package index line", RED, cursor_y);
            return;
        }

        flint_package_t package;
        int parsed = flint_parse_package(line, &package);
        if (parsed < 0)
        {
            f_close(&file);
            flint_line("flint: invalid package index entry", RED, cursor_y);
            return;
        }
        if (parsed == 1 && flint_contains(package.name, term))
        {
            uint32_t name_position = 2;
            if (package.category[0] != '\0')
            {
                print(package.category, LIGHT_GREY, name_position, *cursor_y);
                name_position += (uint32_t)strlen(package.category);
                print("/", LIGHT_GREY, name_position++, *cursor_y);
            }
            print(package.name, LIGHT_GREY, name_position, *cursor_y);
            println(package.version, CYAN,
                    name_position + strlen(package.name) + 2, cursor_y);
            shown++;
            if (shown >= 24)
            {
                break;
            }
        }
    }
    f_close(&file);
    if (shown == 0)
    {
        flint_line("flint: no matches", RED, cursor_y);
    }
}

// Find a package by name.
static int flint_find_package(const char *query, flint_package_t *package, int exact, int *cursor_y)
{
    FIL file;
    if (!flint_open_index(&file, cursor_y))
    {
        return -1;
    }
    char line[FLINT_LINE_MAX];

    for (;;)
    {
        int read_result = flint_read_line(&file, line, sizeof(line));
        if (read_result == 0)
        {
            break;
        }
        if (read_result < 0)
        {
            f_close(&file);
            flint_line("flint: invalid or unreadable package index line", RED, cursor_y);
            return -1;
        }

        flint_package_t current;
        int parsed = flint_parse_package(line, &current);
        if (parsed < 0)
        {
            f_close(&file);
            flint_line("flint: invalid package index entry", RED, cursor_y);
            return -1;
        }
        if (parsed == 0)
        {
            continue;
        }

        int matches = exact ? (strcmp(current.name, query) == 0 ||
                               flint_matches_path(&current, query))
                            : (flint_contains(current.name, query) ||
                               flint_matches_path(&current, query));
        if (matches)
        {
            *package = current;
            f_close(&file);
            return 1;
        }
    }
    f_close(&file);
    return 0;
}

// Show package details.
static void flint_info(const char *query, int *cursor_y)
{
    flint_package_t package;
    int found = flint_find_package(query, &package, 1, cursor_y);
    if (found == 0)
    {
        found = flint_find_package(query, &package, 0, cursor_y);
    }
    if (found < 0)
    {
        return;
    }
    if (found == 0)
    {
        flint_line("flint: package not found", WHITE, cursor_y);
        return;
    }
    flint_line("Package: ", WHITE, cursor_y);
    print(package.name, LIGHT_GREY, 9, *cursor_y - 1);
    if (package.category[0] != '\0')
    {
        flint_line("Category: ", WHITE, cursor_y);
        print(package.category, LIGHT_GREY, 9, *cursor_y - 1);
    }
    flint_line("Version: ", WHITE, cursor_y);
    print(package.version, LIGHT_GREY, 9, *cursor_y - 1);
    flint_line("URL: ", WHITE, cursor_y);
    print(package.url, LIGHT_GREY, 5, *cursor_y - 1);
}

// Download and install a package.
static void flint_install(const char *query, int *cursor_y)
{
    flint_package_t package;
    int found = flint_find_package(query, &package, 1, cursor_y);
    if (found == 0)
    {
        found = flint_find_package(query, &package, 0, cursor_y);
    }
    if (found < 0)
    {
        return;
    }
    if (found == 0)
    {
        flint_line("flint: package not found", WHITE, cursor_y);
        return;
    }

    char destination[FLINT_ARCHIVE_PATH_MAX];
    const char prefix[] = FLINT_PKG_DIR "/";
    const char suffix[] = ".gpkg.tar";
    uint32_t position = sizeof(prefix) - 1;
    uint32_t name_length = (uint32_t)strlen(package.name);
    if (position + name_length + sizeof(suffix) > sizeof(destination))
    {
        flint_line("flint: package name is too long for local archive path", RED, cursor_y);
        return;
    }
    memcpy(destination, prefix, position);
    memcpy(destination + position, package.name, name_length);
    position += name_length;
    memcpy(destination + position, suffix, sizeof(suffix));

    if (!flint_ensure_dirs())
    {
        flint_line("flint: could not create package directory", RED, cursor_y);
        return;
    }
    flint_line("flint: downloading ", WHITE, cursor_y);
    print(package.name, LIGHT_GREY, 19, *cursor_y - 1);
    if (!net_http_get_file(package.url, destination, cursor_y))
    {
        flint_line("flint: package download failed, maybe you don't have an internet connection?", RED, cursor_y);
        return;
    }
    flint_line("flint: download complete", WHITE, cursor_y);
    flint_line("flint: installing package...", WHITE, cursor_y);

    char executable[64];
    pkg_install_result_t install_result =
        pkg_install_gpkg(destination, executable, sizeof(executable));
    if (install_result == PKG_INSTALL_PARTIAL)
    {
        flint_line("flint: package installed partially; some files could not be written",
                   RED, cursor_y);
    }
    else if (install_result != PKG_INSTALL_OK)
    {
        switch (install_result)
        {
        case PKG_INSTALL_OPEN_FAILED:
            flint_line("flint: could not open downloaded archive", RED, cursor_y);
            break;
        case PKG_INSTALL_TOO_LARGE:
            flint_line("flint: downloaded archive exceeds size limit", RED, cursor_y);
            break;
        case PKG_INSTALL_READ_FAILED:
            flint_line("flint: could not read downloaded archive", RED, cursor_y);
            break;
        case PKG_INSTALL_EMPTY:
            flint_line("flint: downloaded archive is empty", RED, cursor_y);
            break;
        case PKG_INSTALL_INVALID_ARCHIVE:
            flint_line("flint: downloaded archive has an invalid tar header", RED, cursor_y);
            break;
        case PKG_INSTALL_MISSING_IMAGE:
            flint_line("flint: downloaded archive does not contain image.tar.zst", RED, cursor_y);
            break;
        case PKG_INSTALL_DECOMPRESS_FAILED:
            flint_line("flint: could not decompress image.tar.zst", RED, cursor_y);
            break;
        case PKG_INSTALL_INVALID_IMAGE:
            flint_line("flint: decompressed image is not a valid tar archive", RED, cursor_y);
            break;
        case PKG_INSTALL_NO_FILES:
            flint_line("flint: package image contains no files", RED, cursor_y);
            break;
        case PKG_INSTALL_WRITE_FAILED:
            flint_line("flint: could not write package files", RED, cursor_y);
            break;
        default:
            flint_line("flint: package installation failed", RED, cursor_y);
            break;
        }
        return;
    }
    else
    {
        flint_line("flint: installed files from downloaded package",
                   WHITE, cursor_y);
    }
    if (executable[0] != '\0')
    {
        return;
    }
}

// Remove a package and its cached archive.
static void flint_uninstall(const char *name, int *cursor_y)
{
    if (!flint_valid_name(name))
    {
        flint_line("Usage: flint uninstall <name>", WHITE, cursor_y);
        return;
    }

    char executable_path[sizeof("/usr/bin/") + FLINT_NAME_MAX + sizeof(".elf")];
    char legacy_executable_path[sizeof("/bin/") + FLINT_NAME_MAX + sizeof(".elf")];
    char archive_path[FLINT_ARCHIVE_PATH_MAX];
    const char executable_prefix[] = "/usr/bin/";
    const char legacy_prefix[] = "/bin/";
    const char bin_suffix[] = ".elf";
    const char package_prefix[] = FLINT_PKG_DIR "/";
    const char package_suffix[] = ".gpkg.tar";
    uint32_t name_length = (uint32_t)strlen(name);
    uint32_t executable_position = sizeof(executable_prefix) - 1;
    uint32_t legacy_position = sizeof(legacy_prefix) - 1;
    uint32_t archive_position = sizeof(package_prefix) - 1;

    memcpy(executable_path, executable_prefix, executable_position);
    memcpy(executable_path + executable_position, name, name_length);
    executable_position += name_length;
    memcpy(executable_path + executable_position, bin_suffix, sizeof(bin_suffix));

    memcpy(legacy_executable_path, legacy_prefix, legacy_position);
    memcpy(legacy_executable_path + legacy_position, name, name_length);
    legacy_position += name_length;
    memcpy(legacy_executable_path + legacy_position, bin_suffix, sizeof(bin_suffix));

    if (archive_position + name_length + sizeof(package_suffix) >
        sizeof(archive_path))
    {
        flint_line("flint: package name is too long for local archive path", RED, cursor_y);
        return;
    }
    memcpy(archive_path, package_prefix, archive_position);
    memcpy(archive_path + archive_position, name, name_length);
    archive_position += name_length;
    memcpy(archive_path + archive_position, package_suffix, sizeof(package_suffix));

    FRESULT executable_result = rm_file(executable_path);
    FRESULT legacy_executable_result = rm_file(legacy_executable_path);
    FRESULT archive_result = rm_file(archive_path);
    int executable_missing = executable_result == FR_NO_FILE || executable_result == FR_NO_PATH;
    int legacy_executable_missing = legacy_executable_result == FR_NO_FILE ||
                                    legacy_executable_result == FR_NO_PATH;
    int archive_missing = archive_result == FR_NO_FILE || archive_result == FR_NO_PATH;

    if ((executable_result != FR_OK && !executable_missing) ||
        (legacy_executable_result != FR_OK && !legacy_executable_missing) ||
        (archive_result != FR_OK && !archive_missing))
    {
        flint_line("flint: could not remove all package files", RED, cursor_y);
        return;
    }
    if (executable_missing && legacy_executable_missing && archive_missing)
    {
        flint_line("flint: no installed executable or cached archive found", RED, cursor_y);
        return;
    }
    flint_line("flint: package has been uninstalled", WHITE, cursor_y);
}

// Run the flint command.
void cmd_flint(char *args, int *cursor_y)
{
    char *input = args;
    char *command = cmd_next_token(&input);
    char *value = cmd_next_token(&input);

    if (command == 0 || strcmp(command, "help") == 0)
    {
        flint_help(cursor_y);
        return;
    }
    if (strcmp(command, "sync") == 0)
    {
        flint_sync(cursor_y);
        return;
    }
    if (strcmp(command, "source") == 0)
    {
        flint_source(cursor_y);
        return;
    }
    if (strcmp(command, "fetch") == 0)
    {
        flint_fetch(&input, cursor_y);
        return;
    }
    if (strcmp(command, "search") == 0)
    {
        flint_search(value, cursor_y);
    }
    else if (strcmp(command, "info") == 0)
    {
        flint_info(value, cursor_y);
    }
    else if (strcmp(command, "install") == 0 || strcmp(command, "add") == 0)
    {
        flint_install(value, cursor_y);
    }
    else if (strcmp(command, "uninstall") == 0 || strcmp(command, "remove") == 0)
    {
        flint_uninstall(value, cursor_y);
    }
    if (strcmp(command, "pkg-clean") == 0)
    {
        FRESULT result = rm_recursive("/flint/packages");
        if (result != FR_OK && result != FR_NO_PATH)
        {
            flint_line("flint: could not wipe package archives", RED, cursor_y);
            return;
        }

        result = make_dir("/flint/packages");
        if (result != FR_OK && result != FR_EXIST)
        {
            flint_line("flint: could not recreate package directory", RED, cursor_y);
            return;
        }

        println("flint: package archives wiped", WHITE, 0, cursor_y);
        return;
    }

    if (value == 0)
    {
        flint_line("Usage: flint < sync | search | info | install/add | uninstall/remove | fetch | source | pkg-clean >", WHITE, cursor_y);
        return;
    }
}
