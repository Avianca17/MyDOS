#ifndef INSTALL_HELPERS_H
#define INSTALL_HELPERS_H

#include <mydos.h>

void run_installer_command(char *line, const mydos_boot_module_t *modules, uint32_t module_count, int *cursor_y);

FRESULT install_bios_bootloader(BYTE target);
int parse_drive_root(const char *path, BYTE *volume);
FRESULT mount_fat32_volume(BYTE volume);

#endif
