#include <mydos.h>
#include <elf/elf.h>
#include <lib/user_api.h>
#include <ff.h>
#include <io.h>
#include <cmd/cmd.h>
#include <shell/env.h>

#define ELF_PT_LOAD 1u
#define ELF_MAX_PHDR 16u
#define ELF_USER_BASE 0x02400000u
#define ELF_MAX_SEGMENT 0x01000000u

extern uint8_t _kernel_end;

static int *elf_active_cursor_y;
static uint32_t elf_run_count;

static void elf_print_line(const char *message, uint8_t color)
{
    if (elf_active_cursor_y == 0 || message == 0)
    {
        return;
    }
    println(message, color, 0, elf_active_cursor_y);
}

static int elf_get_date(uint8_t *day, uint8_t *month, uint8_t *year)
{
    if (day == 0 || month == 0 || year == 0)
    {
        return 0;
    }
    *day = bcd2dec(rtc_read(0x07));
    *month = bcd2dec(rtc_read(0x08));
    *year = bcd2dec(rtc_read(0x09));
    return 1;
}

static uint32_t elf_get_uptime_seconds(void)
{
    return cmd_elapsed_uptime_seconds();
}

static uint32_t elf_get_total_ram_mb(void)
{
    return get_total_ram_mb(cmd_get_mbi());
}

static const char *elf_get_username(void)
{
    return shell_env_get_username();
}

static const char *elf_get_hostname(void)
{
    return shell_env_get_hostname();
}

static int elf_get_time(uint8_t *hour, uint8_t *minute, uint8_t *second)
{
    if (hour == 0 || minute == 0 || second == 0)
    {
        return 0;
    }

    uint8_t first_second;
    uint8_t last_second;
    do
    {
        while ((rtc_read(0x0A) & 0x80u) != 0)
        {
        }
        first_second = bcd2dec(rtc_read(0x00));
        *minute = bcd2dec(rtc_read(0x02));
        *hour = bcd2dec(rtc_read(0x04));
        last_second = bcd2dec(rtc_read(0x00));
    } while (first_second != last_second);

    *second = last_second;
    return *hour < 24 && *minute < 60 && *second < 60;
}

static int elf_poll_key(void)
{
    keyboard_event_t event;
    while (keyboard_poll_event(&event))
    {
        if (event.pressed && event.key > 0 && event.key < KEYBOARD_KEY_SHIFT)
        {
            return event.key;
        }
    }
    return -1;
}

static void *elf_heap_alloc(uint32_t size)
{
    return malloc(size);
}

static void elf_heap_free(void *pointer)
{
    free(pointer);
}

static void *elf_file_open(const char *path, uint32_t flags)
{
    const uint32_t allowed_flags = MYDOS_FILE_READ | MYDOS_FILE_WRITE |
                                   MYDOS_FILE_CREATE | MYDOS_FILE_TRUNCATE;
    if (path == 0 || (flags & ~allowed_flags) != 0 ||
        (flags & (MYDOS_FILE_READ | MYDOS_FILE_WRITE)) == 0 ||
        ((flags & MYDOS_FILE_CREATE) != 0 &&
         (flags & MYDOS_FILE_WRITE) == 0) ||
        ((flags & MYDOS_FILE_TRUNCATE) != 0 &&
         (flags & (MYDOS_FILE_CREATE | MYDOS_FILE_WRITE)) !=
             (MYDOS_FILE_CREATE | MYDOS_FILE_WRITE)))
    {
        return 0;
    }

    BYTE mode = 0;
    if ((flags & MYDOS_FILE_READ) != 0)
    {
        mode |= FA_READ;
    }
    if ((flags & MYDOS_FILE_WRITE) != 0)
    {
        mode |= FA_WRITE;
    }
    if ((flags & MYDOS_FILE_CREATE) != 0)
    {
        mode |= (flags & MYDOS_FILE_TRUNCATE) != 0
                    ? FA_CREATE_ALWAYS
                    : FA_OPEN_ALWAYS;
    }

    FIL *file = malloc(sizeof(*file));
    if (file == 0)
    {
        return 0;
    }
    if (f_open(file, path, mode) != FR_OK)
    {
        free(file);
        return 0;
    }
    return file;
}

static int32_t elf_file_read(void *handle, void *buffer, uint32_t length)
{
    if (handle == 0 || (buffer == 0 && length != 0) ||
        length > INT32_MAX)
    {
        return -1;
    }
    if (length == 0)
    {
        return 0;
    }
    UINT bytes_read = 0;
    if (f_read((FIL *)handle, buffer, length, &bytes_read) != FR_OK)
    {
        return -1;
    }
    return (int32_t)bytes_read;
}

static int32_t elf_file_write(void *handle, const void *buffer, uint32_t length)
{
    if (handle == 0 || (buffer == 0 && length != 0) ||
        length > INT32_MAX)
    {
        return -1;
    }
    if (length == 0)
    {
        return 0;
    }
    UINT bytes_written = 0;
    if (f_write((FIL *)handle, buffer, length, &bytes_written) != FR_OK)
    {
        return -1;
    }
    return (int32_t)bytes_written;
}

static int32_t elf_file_seek(void *handle, int32_t offset, int origin)
{
    if (handle == 0)
    {
        return -1;
    }

    FIL *file = handle;
    uint32_t base;
    if (origin == MYDOS_SEEK_SET)
    {
        base = 0;
    }
    else if (origin == MYDOS_SEEK_CUR)
    {
        base = f_tell(file);
    }
    else if (origin == MYDOS_SEEK_END)
    {
        base = f_size(file);
    }
    else
    {
        return -1;
    }

    uint32_t target;
    if (offset >= 0)
    {
        if (base > UINT32_MAX - (uint32_t)offset)
        {
            return -1;
        }
        target = base + (uint32_t)offset;
    }
    else
    {
        uint32_t magnitude = (uint32_t)(-(offset + 1)) + 1u;
        if (base < magnitude)
        {
            return -1;
        }
        target = base - magnitude;
    }
    if (f_lseek(file, target) != FR_OK || f_tell(file) > INT32_MAX)
    {
        return -1;
    }
    return (int32_t)f_tell(file);
}

static int elf_file_close(void *handle)
{
    if (handle == 0)
    {
        return -1;
    }
    FIL *file = handle;
    FRESULT result = f_close(file);
    free(file);
    return result == FR_OK ? 0 : -1;
}

static uint16_t elf_read16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | ((uint16_t)bytes[1] << 8));
}

static uint32_t elf_read32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static int elf_read_exact(FIL *file, void *buffer, uint32_t length)
{
    UINT read = 0;
    return f_read(file, buffer, length, &read) == FR_OK && read == length;
}

static int elf_range_in_mmap(unsigned int mbi, uint32_t start, uint32_t end)
{
    unsigned int *info = (unsigned int *)mbi;
    if ((info[0] & 0x40u) == 0)
    {
        return 0;
    }

    uint32_t offset = 0;
    uint32_t length = info[11];
    uint32_t address = info[12];
    while (offset + 20 <= length)
    {
        struct mmap_entry
        {
            uint32_t size;
            uint32_t address_low;
            uint32_t address_high;
            uint32_t length_low;
            uint32_t length_high;
            uint32_t type;
        } __attribute__((packed)) *entry =
            (struct mmap_entry *)(address + offset);

        if (entry->type == 1u && entry->address_high == 0 &&
            entry->address_low <= start &&
            end <= entry->address_low + entry->length_low)
        {
            return 1;
        }
        offset += entry->size + 4u;
    }
    return 0;
}

static int elf_range_usable(unsigned int mbi, uint32_t start, uint32_t end)
{
    if (mbi == 0 || start >= end)
    {
        return 0;
    }
    unsigned int *info = (unsigned int *)mbi;
    uint32_t ram_end = 0;
    if ((info[0] & 0x01u) != 0)
    {
        ram_end = 0x00100000u + (info[1] + info[2]) * 1024u;
    }
    if (ram_end != 0 && end > ram_end)
    {
        return 0;
    }
    if ((info[0] & 0x40u) != 0 && !elf_range_in_mmap(mbi, start, end))
    {
        return 0;
    }
    return 1;
}

int elf_run(const char *path, unsigned int mbi, int argc, char **argv,
            int *cursor_y, int *exit_code)
{
    if (path == 0 || cursor_y == 0 || exit_code == 0)
    {
        return 0;
    }
    *exit_code = 0;

    FIL file;
    if (f_open(&file, path, FA_READ) != FR_OK)
    {
        return 0;
    }

    uint8_t header[52];
    if (!elf_read_exact(&file, header, sizeof(header)))
    {
        f_close(&file);
        return 0;
    }
    if (header[0] != 0x7F || header[1] != 'E' || header[2] != 'L' ||
        header[3] != 'F' || header[4] != 1 || header[5] != 1 ||
        elf_read16(header + 16) != 2 || elf_read16(header + 18) != 3 ||
        elf_read32(header + 20) != 1)
    {
        f_close(&file);
        return 0;
    }

    uint32_t entry_offset = elf_read32(header + 24);
    uint32_t phdr_offset = elf_read32(header + 28);
    uint16_t phdr_size = elf_read16(header + 42);
    uint16_t phdr_count = elf_read16(header + 44);
    if (phdr_size < 32 || phdr_count == 0 || phdr_count > ELF_MAX_PHDR ||
        phdr_offset == 0)
    {
        f_close(&file);
        return 0;
    }

    uint32_t minimum = UINT32_MAX;
    uint32_t maximum = 0;
    uint8_t phdr[32];
    for (uint16_t i = 0; i < phdr_count; i++)
    {
        if (f_lseek(&file, phdr_offset + i * phdr_size) != FR_OK ||
            !elf_read_exact(&file, phdr, sizeof(phdr)))
        {
            f_close(&file);
            return 0;
        }
        if (elf_read32(phdr) != ELF_PT_LOAD)
        {
            continue;
        }
        uint32_t vaddr = elf_read32(phdr + 8);
        uint32_t file_size = elf_read32(phdr + 16);
        uint32_t memory_size = elf_read32(phdr + 20);
        if (vaddr < ELF_USER_BASE || file_size > memory_size ||
            memory_size == 0 || memory_size > ELF_MAX_SEGMENT ||
            vaddr + memory_size < vaddr)
        {
            f_close(&file);
            return 0;
        }
        if (vaddr < minimum)
        {
            minimum = vaddr;
        }
        if (vaddr + memory_size > maximum)
        {
            maximum = vaddr + memory_size;
        }
    }
    if (maximum == 0 || minimum == UINT32_MAX)
    {
        f_close(&file);
        return 0;
    }

    uint32_t kernel_end = (uint32_t)&_kernel_end;
    if (minimum < kernel_end + 0x00100000u)
    {
        println("trml: program memory overlaps the kernel", RED, 0, cursor_y);
        f_close(&file);
        return 0;
    }
    if (!elf_range_usable(mbi, minimum, maximum))
    {
        println("trml: program address is outside usable RAM", RED, 0, cursor_y);
        f_close(&file);
        return 0;
    }
    if (entry_offset < minimum || entry_offset >= maximum)
    {
        println("trml: invalid ELF entry point", RED, 0, cursor_y);
        f_close(&file);
        return 0;
    }

    for (uint16_t i = 0; i < phdr_count; i++)
    {
        if (f_lseek(&file, phdr_offset + i * phdr_size) != FR_OK ||
            !elf_read_exact(&file, phdr, sizeof(phdr)) ||
            elf_read32(phdr) != ELF_PT_LOAD)
        {
            continue;
        }
        uint32_t file_offset = elf_read32(phdr + 4);
        uint32_t vaddr = elf_read32(phdr + 8);
        uint32_t file_size = elf_read32(phdr + 16);
        uint32_t memory_size = elf_read32(phdr + 20);
        uint8_t *destination = (uint8_t *)vaddr;

        if (file_size != 0)
        {
            if (f_lseek(&file, file_offset) != FR_OK ||
                !elf_read_exact(&file, destination, file_size))
            {
                f_close(&file);
                return 0;
            }
        }
        if (memory_size > file_size)
        {
            memset(destination + file_size, 0, memory_size - file_size);
        }
    }
    f_close(&file);

    mydos_user_entry_t entry = (mydos_user_entry_t)(uintptr_t)entry_offset;
    const mydos_user_api_t user_api = {
        15,
        print,
        scrl,
        keyboard_getchar,
        cursor_y,
        elf_print_line,
        vga_screen_width(),
        vga_screen_height(),
        elf_run_count++,
        elf_get_time,
        elf_poll_key,
        elf_heap_alloc,
        elf_heap_free,
        elf_file_open,
        elf_file_read,
        elf_file_write,
        elf_file_seek,
        elf_file_close,
        move_cursor,
        scroll_screen_region,
        wait,
        clear_screen,
        pc_speaker_beep,
        print_logo_at,
        elf_get_date,
        elf_get_uptime_seconds,
        elf_get_total_ram_mb,
        elf_get_username,
        elf_get_hostname};
    elf_active_cursor_y = cursor_y;
    *exit_code = entry(argc, argv, &user_api);
    elf_active_cursor_y = 0;
    return 1;
}
