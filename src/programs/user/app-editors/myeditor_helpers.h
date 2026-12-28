#ifndef MYEDITOR_HELPERS_H
#define MYEDITOR_HELPERS_H

#include <mydos.h>
#include <lib/user_api.h>

#define EDITOR_START_X 1
#define EDITOR_START_Y 3
#define EDITOR_MAX_ROWS 56
#define EDITOR_MAX_COLUMNS 158
#define EDITOR_FILENAME_MAX 64
#define EDITOR_STATUS_X 36
#define EDITOR_STATUS_Y 1
#define EDITOR_MAX_WIDTH 160
#define EDITOR_MAX_HEIGHT 60

typedef enum
{
    EDITOR_LOAD_OK,
    EDITOR_LOAD_TOO_LARGE,
    EDITOR_LOAD_INVALID_TEXT,
    EDITOR_LOAD_IO_ERROR
} editor_load_status;

typedef enum
{
    SYNTAX_REGULAR,
    SYNTAX_CONFIG,
    SYNTAX_C
} editor_syntax_highlighting;

extern const mydos_user_api_t *editor_api;
extern int line_lengths[EDITOR_MAX_ROWS];
extern int line_count;
extern int cursor_x;
extern int cursor_y;
extern char current_filename[EDITOR_FILENAME_MAX + 1];
extern int has_filename;
extern int has_unsaved_changes;
extern editor_syntax_highlighting current_syntax;

void editor_ui(void);
editor_load_status load_document(const char *filename);
void show_status(const char *message, uint8_t color);
void draw_document(void);
int confirm(const char *message);
void save_file(void);
int open_file(void);
void delete_character(int row, int column);
int join_with_previous_line(int row);
int split_line(int row, int column);
void insert_character(int row, int column, char character);
int editor_columns(void);
void editor_clear(void);
void color_conf_line(const char *line, int length, uint8_t *colors);
void color_c_line(const char *line, int length, uint8_t *colors);
editor_syntax_highlighting detect_syntax(const char *filename);

#endif
