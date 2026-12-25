#ifndef MYDOS_UPTIME_HELPERS_H
#define MYDOS_UPTIME_HELPERS_H

#include <stdint.h>

void uptime_append_text(char *out, uint32_t *position, const char *text);
void uptime_append_uint(char *out, uint32_t *position, uint32_t value);
void uptime_append_clock(char *out, uint32_t *position, uint32_t value);

#endif
