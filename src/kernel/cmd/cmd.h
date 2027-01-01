#ifndef MYDOS_CMD_H
#define MYDOS_CMD_H

#include <mydos.h>

typedef void (*cmd_fn_t)(char *args, int *cursor_y);

int cmd_run(const char *name, char *args, int *cursor_y);
unsigned int cmd_complete(const char *prefix, char *out, unsigned int capacity);

char *cmd_next_token(char **input);
int cmd_parse_drive_root(const char *path, BYTE *volume);

void cmd_set_mbi(unsigned int mbi);
unsigned int cmd_get_mbi(void);

void cmd_uptime_init(void);
unsigned int cmd_elapsed_uptime_seconds(void);
void cmd_format_short_uptime(unsigned int elapsed, char *out);

void cmd_change_theme(char *args, int *cursor_y);
void cmd_loadkeys(char *args, int *cursor_y);
void cmd_dhcp(char *args, int *cursor_y);
void cmd_ping(char *args, int *cursor_y);
void cmd_set(char *args, int *cursor_y);
// void cmd_doom(char *args, int *cursor_y);
void cmd_mkfile(char *args, int *cursor_y);
void cmd_cp(char *args, int *cursor_y);
void cmd_mv(char *args, int *cursor_y);
void cmd_rm(char *args, int *cursor_y);
void cmd_mkdir(char *args, int *cursor_y);
void cmd_ls(char *args, int *cursor_y);
void cmd_tree(char *args, int *cursor_y);
void cmd_find(char *args, int *cursor_y);
void cmd_grep(char *args, int *cursor_y);
void cmd_lsdrv(char *args, int *cursor_y);
void cmd_mkfat(char *args, int *cursor_y);
void cmd_cd(char *args, int *cursor_y);
void cmd_read(char *args, int *cursor_y);
void cmd_pwd(char *args, int *cursor_y);
void cmd_larry(char *args, int *cursor_y);
void cmd_mascot(char *args, int *cursor_y);
void cmd_mk_mbr_part(char *args, int *cursor_y);
void cmd_shtdwn(char *args, int *cursor_y);
void cmd_kp(char *args, int *cursor_y);
void cmd_rbt(char *args, int *cursor_y);
void cmd_flint(char *args, int *cursor_y);
void cmd_chdrive(char *args, int *cursor_y);
void cmd_chdrvlabel(char *args, int *cursor_y);

#endif
