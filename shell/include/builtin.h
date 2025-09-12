#ifndef BUILTIN_H
#define BUILTIN_H
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#include "activities.h"
#include "ping_cmd.h"
#include "job_control.h"

// Function declarations for builtin commands
int handle_hop(char **args, int arg_count);
int handle_reveal(char **args, int arg_count);
int handle_log(char **typed_args, int typed_argc);
int handle_echo(char **args, int arg_count);
int is_builtin_command(const char *cmd);
void extract_command_tokens(const char *input, char **args, int *arg_count);
void free_command_tokens(char **args, int arg_count);
#endif
