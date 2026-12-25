#ifndef MYDOS_SHELL_EXTERNAL_H
#define MYDOS_SHELL_EXTERNAL_H

int shell_run_external(const char *name, char *args, int *cursor_y);
unsigned int shell_complete_external(const char *prefix, char *out, unsigned int capacity);

#endif
