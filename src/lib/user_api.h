#ifndef MYDOS_USER_API_H
#define MYDOS_USER_API_H

#include <stdint.h>

typedef void (*mydos_print_fn)(const char *message, uint8_t color, int x, int y);
typedef void (*mydos_print_line_fn)(const char *message, uint8_t color);
typedef void (*mydos_scroll_fn)(int *cursor_y);
typedef int (*mydos_getchar_fn)(void);
typedef int (*mydos_get_time_fn)(uint8_t *hour, uint8_t *minute, uint8_t *second);
typedef int (*mydos_poll_key_fn)(void);
typedef void (*mydos_wait_ms_fn)(uint32_t ms);
typedef void (*mydos_clear_screen_fn)(void);
typedef void (*mydos_beep_fn)(void);
typedef void (*mydos_print_logo_at_fn)(int x, int y);
typedef int (*mydos_get_date_fn)(uint8_t *day, uint8_t *month, uint8_t *year);
typedef uint32_t (*mydos_get_uptime_seconds_fn)(void);
typedef uint32_t (*mydos_get_total_ram_mb_fn)(void);
typedef const char *(*mydos_get_text_fn)(void);
typedef void *(*mydos_heap_alloc_fn)(uint32_t size);
typedef void (*mydos_heap_free_fn)(void *pointer);
typedef void *(*mydos_file_open_fn)(const char *path, uint32_t flags);
typedef int32_t (*mydos_file_read_fn)(void *file, void *buffer, uint32_t length);
typedef int32_t (*mydos_file_write_fn)(void *file, const void *buffer, uint32_t length);
typedef int32_t (*mydos_file_seek_fn)(void *file, int32_t offset, int origin);
typedef int (*mydos_file_close_fn)(void *file);
typedef void (*mydos_move_cursor_fn)(int x, int y);
typedef void (*mydos_scroll_region_fn)(int first_row, int last_row, int rows);

#define MYDOS_FILE_READ 0x01u
#define MYDOS_FILE_WRITE 0x02u
#define MYDOS_FILE_CREATE 0x04u
#define MYDOS_FILE_TRUNCATE 0x08u

#define MYDOS_SEEK_SET 0
#define MYDOS_SEEK_CUR 1
#define MYDOS_SEEK_END 2

typedef struct
{
    uint32_t version;
    mydos_print_fn print;
    mydos_scroll_fn scroll;
    mydos_getchar_fn getchar;
    int *cursor_y;
    mydos_print_line_fn println;
    int screen_width;
    int screen_height;
    uint32_t run_count;
    mydos_get_time_fn get_time;
    mydos_poll_key_fn poll_key;
    mydos_heap_alloc_fn heap_alloc;
    mydos_heap_free_fn heap_free;
    mydos_file_open_fn file_open;
    mydos_file_read_fn file_read;
    mydos_file_write_fn file_write;
    mydos_file_seek_fn file_seek;
    mydos_file_close_fn file_close;
    mydos_move_cursor_fn move_cursor;
    mydos_scroll_region_fn scroll_region;
    mydos_wait_ms_fn wait_ms;
    mydos_clear_screen_fn clear_screen;
    mydos_beep_fn beep;
    mydos_print_logo_at_fn print_logo_at;
    mydos_get_date_fn get_date;
    mydos_get_uptime_seconds_fn get_uptime_seconds;
    mydos_get_total_ram_mb_fn get_total_ram_mb;
    mydos_get_text_fn get_username;
    mydos_get_text_fn get_hostname;
} mydos_user_api_t;

typedef int (*mydos_user_entry_t)(int argc, char **argv, const mydos_user_api_t *api);

#endif
