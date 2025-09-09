#ifndef BUILTIN_H
#define BUILTIN_H
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

// Function declarations for builtin commands
int handle_hop(char **args, int arg_count);
int handle_reveal(char **args, int arg_count);
int handle_log(char **args, int arg_count, char *input_line);
int is_builtin_command(const char *cmd);
void extract_command_tokens(const char *input, char **args, int *arg_count);
void free_command_tokens(char **args, int arg_count);
#endif
