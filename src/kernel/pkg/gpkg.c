#include <mydos.h>
#include <ff.h>
#include <pkg/pkg.h>

/* Disk-file limits; neither value reserves a buffer in RAM. */
#define GPKG_ARCHIVE_MAX (32u * 1024u * 1024u)
#define GPKG_IMAGE_MAX_SIZE (64u * 1024u * 1024u)
#define GPKG_TAR_BLOCK 512u
#define GPKG_PATH_MAX 192u
#define GPKG_TEMP_IMAGE_PATH "/tmp/flint/image.tar"

static int gpkg_make_directories(const char *path);

static int gpkg_parse_octal(const unsigned char *field, unsigned int length, unsigned int *value)
{
    unsigned int parsed = 0;
    int found_digit = 0;
    int ended = 0;

    for (unsigned int i = 0; i < length; i++)
    {
        unsigned char character = field[i];
        if (character == '\0' || character == ' ')
        {
            if (found_digit)
            {
                ended = 1;
            }
            continue;
        }
        if (character < '0' || character > '7' || ended)
        {
            return 0;
        }
        if (parsed > (0xFFFFFFFFu - (unsigned int)(character - '0')) / 8u)
        {
            return 0;
        }
        parsed = parsed * 8u + (unsigned int)(character - '0');
        found_digit = 1;
    }
    *value = parsed;
    return found_digit;
}

static int gpkg_header_valid(const unsigned char *header)
{
    unsigned int expected;
    unsigned int actual = 0;

    if (!gpkg_parse_octal(header + 148, 8, &expected))
    {
        return 0;
    }
    for (unsigned int i = 0; i < GPKG_TAR_BLOCK; i++)
    {
        actual += (i >= 148 && i < 156) ? (unsigned int)' ' : header[i];
    }
    return actual == expected;
}

static unsigned int gpkg_field_length(const unsigned char *field,
                                      unsigned int limit)
{
    unsigned int length = 0;
    while (length < limit && field[length] != '\0')
    {
        length++;
    }
    return length;
}

static int gpkg_tar_path(const unsigned char *header, char *path,
                         unsigned int capacity)
{
    unsigned int name_length = gpkg_field_length(header, 100);
    unsigned int prefix_length = gpkg_field_length(header + 345, 155);
    unsigned int position = 0;

    if (name_length == 0)
    {
        return 0;
    }
    if (prefix_length != 0)
    {
        if (prefix_length + 1 + name_length >= capacity)
        {
            return 0;
        }
        memcpy(path, header + 345, prefix_length);
        position = prefix_length;
        path[position++] = '/';
    }
    else if (name_length >= capacity)
    {
        return 0;
    }
    memcpy(path + position, header, name_length);
    position += name_length;
    path[position] = '\0';

    while (position > 1 && path[position - 1] == '/')
    {
        path[--position] = '\0';
    }
    if (path[0] == '/' || path[0] == '\\')
    {
        return 0;
    }
    for (unsigned int start = 0, i = 0; i <= position; i++)
    {
        if (path[i] == '\\')
        {
            return 0;
        }
        if (path[i] == '/' || path[i] == '\0')
        {
            unsigned int length = i - start;
            if (length == 2 && path[start] == '.' && path[start + 1] == '.')
            {
                return 0;
            }
            if (length == 1 && path[start] == '.')
            {
                return 0;
            }
            start = i + 1;
        }
    }
    return 1;
}

static int gpkg_suffix(const char *text, const char *suffix)
{
    unsigned int text_length = (unsigned int)strlen(text);
    unsigned int suffix_length = (unsigned int)strlen(suffix);
    return text_length >= suffix_length &&
           strcmp(text + text_length - suffix_length, suffix) == 0;
}

static int gpkg_read_exact(FIL *file, void *buffer, uint32_t length)
{
    UINT read = 0;
    return f_read(file, buffer, length, &read) == FR_OK && read == length;
}

static int gpkg_header_empty(const unsigned char *header)
{
    for (unsigned int i = 0; i < GPKG_TAR_BLOCK; i++)
    {
        if (header[i] != 0)
        {
            return 0;
        }
    }
    return 1;
}

static pkg_install_result_t gpkg_decompress_img_to_file(FIL *archive, const char *img_path)
{
    FSIZE_t archive_size = f_size(archive);
    if (archive_size > GPKG_ARCHIVE_MAX)
    {
        return PKG_INSTALL_TOO_LARGE;
    }

    unsigned char header[GPKG_TAR_BLOCK];
    FSIZE_t offset = 0;

    while (offset <= archive_size &&
           archive_size - offset >= GPKG_TAR_BLOCK)
    {
        if (f_lseek(archive, offset) != FR_OK ||
            !gpkg_read_exact(archive, header, sizeof(header)))
        {
            return PKG_INSTALL_INVALID_ARCHIVE;
        }
        if (gpkg_header_empty(header))
        {
            break;
        }
        if (!gpkg_header_valid(header))
        {
            return PKG_INSTALL_INVALID_ARCHIVE;
        }

        unsigned int file_size;
        if (!gpkg_parse_octal(header + 124, 12, &file_size))
        {
            return PKG_INSTALL_INVALID_ARCHIVE;
        }

        FSIZE_t data_offset = offset + GPKG_TAR_BLOCK;

        if (data_offset > archive_size ||
            (FSIZE_t)file_size > archive_size - data_offset)
        {
            return PKG_INSTALL_INVALID_ARCHIVE;
        }

        FSIZE_t padded_size =
            ((FSIZE_t)file_size + GPKG_TAR_BLOCK - 1u) &
            ~((FSIZE_t)GPKG_TAR_BLOCK - 1u);

        if (padded_size > archive_size - data_offset)
        {
            return PKG_INSTALL_INVALID_ARCHIVE;
        }

        char name[GPKG_PATH_MAX];
        if (gpkg_tar_path(header, name, sizeof(name)) &&
            gpkg_suffix(name, "image.tar.zst"))
        {
            if (header[156] != '\0' && header[156] != '0')
            {
                return PKG_INSTALL_INVALID_ARCHIVE;
            }
            if (!gpkg_make_directories(img_path))
            {
                return PKG_INSTALL_WRITE_FAILED;
            }

            FIL image;
            if (f_open(&image, img_path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
            {
                return PKG_INSTALL_WRITE_FAILED;
            }
            if (f_lseek(archive, data_offset) != FR_OK)
            {
                f_close(&image);
                f_unlink(img_path);
                return PKG_INSTALL_INVALID_ARCHIVE;
            }

            int decompressed = mydos_zstd_decompress_stream(
                archive, file_size, &image, GPKG_IMAGE_MAX_SIZE);
            FRESULT close_result = f_close(&image);
            if (!decompressed || close_result != FR_OK)
            {
                f_unlink(img_path);
                return decompressed ? PKG_INSTALL_WRITE_FAILED :
                                      PKG_INSTALL_DECOMPRESS_FAILED;
            }
            return PKG_INSTALL_OK;
        }

        offset = data_offset + padded_size;
    }
    return PKG_INSTALL_MISSING_IMAGE;
}

static int gpkg_make_directories(const char *path)
{
    char directory[GPKG_PATH_MAX];
    unsigned int length = (unsigned int)strlen(path);

    if (length == 0 || length >= sizeof(directory))
    {
        return 0;
    }
    memcpy(directory, path, length + 1);
    for (unsigned int i = 1; i <= length; i++)
    {
        if (directory[i] == '/' || directory[i] == '\0')
        {
            if (directory[i] == '\0' && i == length)
            {
                break;
            }
            char saved = directory[i];
            directory[i] = '\0';
            if (directory[0] == '/' && directory[1] == '\0')
            {
                directory[i] = saved;
                continue;
            }
            FRESULT result = f_mkdir(directory);
            if (result != FR_OK && result != FR_EXIST)
            {
                return 0;
            }
            directory[i] = saved;
        }
    }
    return 1;
}

static int gpkg_make_directory(const char *path)
{
    char directory[GPKG_PATH_MAX];
    unsigned int length = (unsigned int)strlen(path);
    if (length == 0 || length >= sizeof(directory))
    {
        return 0;
    }
    memcpy(directory, path, length + 1);
    while (length > 1 && directory[length - 1] == '/')
    {
        directory[--length] = '\0';
    }
    if (!gpkg_make_directories(directory))
    {
        return 0;
    }
    FRESULT result = f_mkdir(directory);
    return result == FR_OK || result == FR_EXIST;
}

static int gpkg_write_file(FIL *image, FSIZE_t data_offset,
                           unsigned int size, const char *path)
{
    if (!gpkg_make_directories(path))
    {
        return 0;
    }

    FIL file;
    if (f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK)
    {
        return 0;
    }
    if (f_lseek(image, data_offset) != FR_OK)
    {
        f_close(&file);
        return 0;
    }

    unsigned int offset = 0;
    unsigned char buffer[4096];
    while (offset < size)
    {
        UINT chunk = size - offset > sizeof(buffer) ?
                         (UINT)sizeof(buffer) : (UINT)(size - offset);
        UINT read = 0;
        UINT written = 0;
        if (f_read(image, buffer, chunk, &read) != FR_OK || read != chunk ||
            f_write(&file, buffer, chunk, &written) != FR_OK ||
            written != chunk)
        {
            f_close(&file);
            return 0;
        }
        offset += chunk;
    }
    return f_close(&file) == FR_OK;
}

static int gpkg_prefix_matches(const char *text, const char *prefix)
{
    while (*prefix != '\0')
    {
        unsigned char text_character = (unsigned char)*text++;
        unsigned char prefix_character = (unsigned char)*prefix++;
        if (text_character >= 'A' && text_character <= 'Z')
        {
            text_character += 'a' - 'A';
        }
        if (prefix_character >= 'A' && prefix_character <= 'Z')
        {
            prefix_character += 'a' - 'A';
        }
        if (text_character != prefix_character)
        {
            return 0;
        }
    }
    return 1;
}

static int gpkg_map_path(const char *source, char *destination,
                         unsigned int capacity)
{
    static const struct
    {
        const char *source;
        const char *destination;
    } executable_prefixes[] = {
        {"usr/bin/", "/usr/bin/"},
        {"usr/sbin/", "/usr/sbin/"},
        {"bin/", "/usr/bin/"},
        {"sbin/", "/usr/sbin/"}};
    static const char *lib_prefixes[] = {"usr/lib/", "usr/lib32/", "lib/", "lib32/"};

    for (unsigned int i = 0;
         i < sizeof(executable_prefixes) / sizeof(executable_prefixes[0]); i++)
    {
        unsigned int source_prefix_length =
            (unsigned int)strlen(executable_prefixes[i].source);
        unsigned int destination_prefix_length =
            (unsigned int)strlen(executable_prefixes[i].destination);
        if (gpkg_prefix_matches(source, executable_prefixes[i].source))
        {
            unsigned int suffix_length =
                (unsigned int)strlen(source + source_prefix_length);
            if (destination_prefix_length + suffix_length >= capacity)
            {
                return 0;
            }
            memcpy(destination, executable_prefixes[i].destination,
                   destination_prefix_length);
            memcpy(destination + destination_prefix_length,
                   source + source_prefix_length, suffix_length + 1);
            return 1;
        }
    }

    for (unsigned int i = 0; i < sizeof(lib_prefixes) / sizeof(lib_prefixes[0]); i++)
    {
        unsigned int prefix_length = (unsigned int)strlen(lib_prefixes[i]);
        if (strncmp(source, lib_prefixes[i], prefix_length) == 0)
        {
            if (9u + strlen(source + prefix_length) >= capacity)
            {
                return 0;
            }
            memcpy(destination, "/usr/lib/", 9);
            memcpy(destination + 9, source + prefix_length,
                   strlen(source + prefix_length) + 1);
            return 1;
        }
    }

    if (strncmp(source, "boot/", 5) == 0)
    {
        unsigned int suffix_length = (unsigned int)strlen(source + 5);
        if (6u + suffix_length >= capacity)
        {
            return 0;
        }
        memcpy(destination, "/boot/", 6);
        memcpy(destination + 6, source + 5, suffix_length + 1);
        return 1;
    }

    if (strncmp(source, "usr/share/", 10) == 0)
    {
        if (10u + 12u + strlen(source + 10) >= capacity)
        {
            return 0;
        }
        memcpy(destination, "/usr/share/", 11);
        memcpy(destination + 11, source + 10, strlen(source + 10) + 1);
        return 1;
    }
    if (strncmp(source, "usr/", 4) == 0)
    {
        if (4u + 5u + strlen(source + 4) >= capacity)
        {
            return 0;
        }
        memcpy(destination, "/usr/", 5);
        memcpy(destination + 5, source + 4, strlen(source + 4) + 1);
        return 1;
    }
    if (strncmp(source, "etc/", 4) == 0)
    {
        if (5u + strlen(source + 4) >= capacity)
        {
            return 0;
        }
        memcpy(destination, "/etc/", 5);
        memcpy(destination + 5, source + 4, strlen(source + 4) + 1);
        return 1;
    }

    if ((unsigned int)strlen(source) + 1u >= capacity)
    {
        return 0;
    }
    memcpy(destination, source, strlen(source) + 1);
    return 1;
}

static void gpkg_copy_basename(char *out, unsigned int capacity,
                               const char *path)
{
    const char *name = path;
    for (const char *character = path; *character != '\0'; character++)
    {
        if (*character == '/')
        {
            name = character + 1;
        }
    }
    unsigned int length = (unsigned int)strlen(name);
    if (length >= capacity)
    {
        length = capacity - 1;
    }
    memcpy(out, name, length);
    out[length] = '\0';
}

static pkg_install_result_t gpkg_install_image(FIL *image,
                                               char *executable_path,
                                               unsigned int executable_capacity)
{
    FSIZE_t image_size = f_size(image);
    FSIZE_t offset = 0;
    int installed = 0;
    int entries = 0;
    int write_failures = 0;

    if (executable_path != 0 && executable_capacity != 0)
    {
        executable_path[0] = '\0';
    }

    while (offset <= image_size &&
           image_size - offset >= GPKG_TAR_BLOCK)
    {
        unsigned char header[GPKG_TAR_BLOCK];
        if (f_lseek(image, offset) != FR_OK ||
            !gpkg_read_exact(image, header, sizeof(header)))
        {
            return PKG_INSTALL_INVALID_IMAGE;
        }
        if (gpkg_header_empty(header))
        {
            break;
        }
        if (!gpkg_header_valid(header))
        {
            return PKG_INSTALL_INVALID_IMAGE;
        }

        unsigned int file_size;
        if (!gpkg_parse_octal(header + 124, 12, &file_size))
        {
            return PKG_INSTALL_INVALID_IMAGE;
        }
        FSIZE_t data_offset = offset + GPKG_TAR_BLOCK;
        if (data_offset > image_size ||
            (FSIZE_t)file_size > image_size - data_offset)
        {
            return PKG_INSTALL_INVALID_IMAGE;
        }
        FSIZE_t padded_size =
            ((FSIZE_t)file_size + GPKG_TAR_BLOCK - 1u) &
            ~((FSIZE_t)GPKG_TAR_BLOCK - 1u);
        if (padded_size > image_size - data_offset)
        {
            return PKG_INSTALL_INVALID_IMAGE;
        }

        char name[GPKG_PATH_MAX];
        unsigned char type = header[156];
        if (gpkg_tar_path(header, name, sizeof(name)) &&
            (type == '\0' || type == '0' || type == '5'))
        {
            const char *relative = name;
            if (strncmp(relative, "image/", 6) == 0)
            {
                relative += 6;
            }
            // The top-level image/ directory is only a container in the
            // package tar. Do not create it relative to the shell's cwd.
            if (type == '5' && strcmp(relative, "image") == 0)
            {
                relative = "";
            }
            if (*relative != '\0')
            {
                entries++;
                char destination[GPKG_PATH_MAX];
                char directory_source[GPKG_PATH_MAX];
                const char *source_path = relative;
                if (type == '5')
                {
                    unsigned int source_length = (unsigned int)strlen(relative);
                    if (source_length + 2u > sizeof(directory_source))
                    {
                        write_failures++;
                        offset = data_offset + padded_size;
                        continue;
                    }
                    memcpy(directory_source, relative, source_length);
                    if (source_length == 0 || relative[source_length - 1] != '/')
                    {
                        directory_source[source_length++] = '/';
                    }
                    directory_source[source_length] = '\0';
                    source_path = directory_source;
                }
                if (gpkg_map_path(source_path, destination, sizeof(destination)))
                {
                    if (type == '5')
                    {
                        unsigned int length = (unsigned int)strlen(destination);
                        while (length > 1 && destination[length - 1] == '/')
                        {
                            destination[--length] = '\0';
                        }
                        if (gpkg_make_directory(destination))
                        {
                            installed++;
                        }
                        else
                        {
                            write_failures++;
                        }
                    }
                    else if (gpkg_write_file(image, data_offset,
                                             file_size, destination))
                    {
                        installed++;
                        if (executable_path != 0 && executable_capacity != 0 &&
                            executable_path[0] == '\0' &&
                            strncmp(destination, "/usr/bin/", 9) == 0)
                        {
                            gpkg_copy_basename(executable_path,
                                               executable_capacity,
                                               destination);
                        }
                    }
                    else
                    {
                        write_failures++;
                    }
                }
                else
                {
                    write_failures++;
                }
            }
        }

        offset = data_offset + padded_size;
    }
    if (entries == 0)
    {
        return PKG_INSTALL_NO_FILES;
    }
    if (write_failures != 0)
    {
        return installed != 0 ? PKG_INSTALL_PARTIAL : PKG_INSTALL_WRITE_FAILED;
    }
    return PKG_INSTALL_OK;
}

int pkg_install_gpkg(const char *archive_path, char *executable_path,
                     unsigned int executable_capacity)
{
    FIL file;
    if (f_open(&file, archive_path, FA_READ) != FR_OK)
    {
        return PKG_INSTALL_OPEN_FAILED;
    }
    FSIZE_t archive_size = f_size(&file);
    if (archive_size > GPKG_ARCHIVE_MAX)
    {
        f_close(&file);
        return PKG_INSTALL_TOO_LARGE;
    }
    if (archive_size == 0)
    {
        f_close(&file);
        return PKG_INSTALL_EMPTY;
    }

    f_unlink(GPKG_TEMP_IMAGE_PATH);
    pkg_install_result_t result =
        gpkg_decompress_img_to_file(&file, GPKG_TEMP_IMAGE_PATH);
    FRESULT archive_close_result = f_close(&file);
    if (result != PKG_INSTALL_OK)
    {
        f_unlink(GPKG_TEMP_IMAGE_PATH);
        return result;
    }
    if (archive_close_result != FR_OK)
    {
        f_unlink(GPKG_TEMP_IMAGE_PATH);
        return PKG_INSTALL_READ_FAILED;
    }

    FIL image;
    if (f_open(&image, GPKG_TEMP_IMAGE_PATH, FA_READ) != FR_OK)
    {
        f_unlink(GPKG_TEMP_IMAGE_PATH);
        return PKG_INSTALL_OPEN_FAILED;
    }
    result = gpkg_install_image(&image, executable_path,
                                executable_capacity);
    FRESULT image_close_result = f_close(&image);
    f_unlink(GPKG_TEMP_IMAGE_PATH);
    if (image_close_result != FR_OK && result == PKG_INSTALL_OK)
    {
        return PKG_INSTALL_READ_FAILED;
    }
    return result;
}
