#ifndef HELP_HELPERS_H
#define HELP_HELPERS_H

#include <lib/user_api.h>
#include <mydos.h>

void help_helpers_init(const mydos_user_api_t *api);
void help_helpers_print(const char *text, unsigned char color, int x, int y);
void help_helpers_println(const char *text, unsigned char color, int x, int *cursor_y);
void help_helpers_scroll(int *cursor_y);

int help_equal(const char *left, const char *right);
int help_is_command(const char *command);

void help_row(const char *text, unsigned char color, int *cursor_y);
void help_section(const char *title, int *cursor_y);
void help_command_header(const char *command, int *cursor_y);
void help_usage(const char *synopsis, int *cursor_y);
void help_description(const char *text, int *cursor_y);
void help_example(const char *example, int *cursor_y);
void help_unknown_command(const char *command, int *cursor_y);

#endif
