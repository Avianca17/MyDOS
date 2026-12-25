#ifndef MYDOS_SHELL_ENV_H
#define MYDOS_SHELL_ENV_H

#define SHELL_PATH_MAX 192
#define SHELL_HOSTNAME_MAX 64
#define SHELL_USERNAME_MAX 32

const char *shell_env_get_path(void);
void shell_env_set_path(const char *path);
const char *shell_env_get_hostname(void);
const char *shell_env_get_username(void);
void shell_env_set_hostname(const char *hostname);
void shell_env_set_username(const char *username);
void shell_env_load_config(void);
FRESULT shell_env_save_hostname(void);
FRESULT shell_env_save_username(void);

#endif
