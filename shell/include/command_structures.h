#ifndef COMMAND_STRUCTURES_H
#define COMMAND_STRUCTURES_H

#include <sys/types.h>

typedef struct atomic_cmd 
{
    char *name;
    char **args;
    char **typed_args;
    char *input_file;           // Last input redirection (for backward compatibility)
    char *output_file;          // Last output redirection (for backward compatibility)
    int append_output;
    int typed_argc;
    // Multiple redirection support
    char **input_files;         // Array of input files for multiple redirections
    char **output_files;        // Array of output files for multiple redirections
    int *output_append;         // Array indicating append mode for each output file
    int input_count;            // Number of input redirections
    int output_count;           // Number of output redirections
} atomic_cmd_t;

typedef struct cmd_group 
{
    atomic_cmd_t **commands;
    int cmd_count;
    int background;
} cmd_group_t;

typedef struct shell_cmd 
{
    cmd_group_t **groups;
    int group_count;
} shell_cmd_t;

// Function declarations
shell_cmd_t *parse_command(const char *input);
cmd_group_t *parse_segment(const char *segment);
void free_shell_cmd(shell_cmd_t *shell);
void free_cmd_group(cmd_group_t *group);
void free_atomic_cmd(atomic_cmd_t *cmd);

#endif
