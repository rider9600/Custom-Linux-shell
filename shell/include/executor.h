#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "command_structures.h"

int is_builtin(const char *name);
int exec_builtin(atomic_cmd_t *cmd);
int execute_single_command(atomic_cmd_t *cmd);
int execute_pipeline(cmd_group_t *grp);
int execute_pipeline_background(cmd_group_t *grp);
int execute_background(cmd_group_t *grp);
int execute_sequential(shell_cmd_t *shell);

#endif
