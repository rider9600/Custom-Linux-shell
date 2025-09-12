#ifndef PROMPT_H
#define PROMPT_H

#include <limits.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

// Function declarations
void init_shell_dirs(void);
void display_prompt(void);
int update_cwd(const char *new_dir);
int change_dir_only(const char *new_dir);
void set_prev_dir(const char *dir);
const char* get_home_dir(void);
const char* get_current_dir(void);
const char* get_prev_dir(void);

#endif

