#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../include/command_structures.h"
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
// Trim whitespace in-place
static char* trim_whitespace(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) *end-- = '\0';
    return s;
}

// Split by a delimiter, return array and count
static char** split_by_char(const char *s, char delim, int *count) {
    char *copy = strdup(s), *p = copy, *start = p;
    int cap = 8, n = 0;
    char **parts = malloc(cap * sizeof(char*));
    while (*p) {
        if (*p == delim) {
            *p = '\0';
            parts[n++] = strdup(trim_whitespace(start));
            start = p+1;
        }
        p++;
    }
    if (*start) parts[n++] = strdup(trim_whitespace(start));
    *count = n;
    free(copy);
    return parts;
}

char** split_by_semicolon(const char *input, int *count) {
    return split_by_char(input, ';', count);
}

char** split_by_pipe(const char *segment, int *count) {
    return split_by_char(segment, '|', count);
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
atomic_cmd_t* parse_atomic_cmd(const char *orig) {
    char *buf = strdup(orig);
    atomic_cmd_t *cmd = calloc(1, sizeof(*cmd));
    cmd->args = malloc(8 * sizeof(char*));
    cmd->typed_args = malloc(8 * sizeof(char*));
    
    // Initialize multiple redirection arrays
    cmd->input_files = malloc(8 * sizeof(char*));
    cmd->output_files = malloc(8 * sizeof(char*));
    cmd->output_append = malloc(8 * sizeof(int));
    cmd->input_count = 0;
    cmd->output_count = 0;
    
    int cap = 8, argc = 0, tcap = 8, targc = 0;
    int input_cap = 8, output_cap = 8;
    char *token, *save;
    for (token = strtok_r(buf, " \t", &save);
         token; token = strtok_r(NULL, " \t", &save)) {
        if (targc >= tcap) cmd->typed_args = realloc(cmd->typed_args, (tcap*=2)*sizeof(char*));
        cmd->typed_args[targc++] = strdup(token);

        if (strcmp(token, "<")==0) {
            char *f = strtok_r(NULL, " \t", &save);
            if (f) {
                // Collect all input redirections
                if (cmd->input_count >= input_cap) {
                    input_cap *= 2;
                    cmd->input_files = realloc(cmd->input_files, input_cap * sizeof(char*));
                }
                cmd->input_files[cmd->input_count++] = strdup(f);
                
                // Keep last one for backward compatibility
                if (cmd->input_file) free(cmd->input_file);
                cmd->input_file = strdup(f);
                
                // Add file to typed_args as well
                if (targc >= tcap) cmd->typed_args = realloc(cmd->typed_args, (tcap*=2)*sizeof(char*));
                cmd->typed_args[targc++] = strdup(f);
            }
        } else if (strcmp(token, ">")==0) {
            char *f = strtok_r(NULL, " \t", &save);
            if (f) { 
                // Collect all output redirections
                if (cmd->output_count >= output_cap) {
                    output_cap *= 2;
                    cmd->output_files = realloc(cmd->output_files, output_cap * sizeof(char*));
                    cmd->output_append = realloc(cmd->output_append, output_cap * sizeof(int));
                }
                cmd->output_files[cmd->output_count] = strdup(f);
                cmd->output_append[cmd->output_count] = 0; // Not append
                cmd->output_count++;
                
                // Keep last one for backward compatibility
                if (cmd->output_file) free(cmd->output_file);
                cmd->output_file = strdup(f); 
                cmd->append_output = 0;
                
                // Add file to typed_args as well
                if (targc >= tcap) cmd->typed_args = realloc(cmd->typed_args, (tcap*=2)*sizeof(char*));
                cmd->typed_args[targc++] = strdup(f);
            }
        } else if (strcmp(token, ">>")==0) {
            char *f = strtok_r(NULL, " \t", &save);
            if (f) { 
                // Collect all output redirections
                if (cmd->output_count >= output_cap) {
                    output_cap *= 2;
                    cmd->output_files = realloc(cmd->output_files, output_cap * sizeof(char*));
                    cmd->output_append = realloc(cmd->output_append, output_cap * sizeof(int));
                }
                cmd->output_files[cmd->output_count] = strdup(f);
                cmd->output_append[cmd->output_count] = 1; // Append
                cmd->output_count++;
                
                // Keep last one for backward compatibility
                if (cmd->output_file) free(cmd->output_file);
                cmd->output_file = strdup(f); 
                cmd->append_output = 1;
                
                // Add file to typed_args as well
                if (targc >= tcap) cmd->typed_args = realloc(cmd->typed_args, (tcap*=2)*sizeof(char*));
                cmd->typed_args[targc++] = strdup(f);
            }
        } else {
            if (argc >= cap) cmd->args = realloc(cmd->args, (cap*=2)*sizeof(char*));
            cmd->args[argc++] = strdup(token);
        }
    }
    cmd->args[argc] = NULL;
    cmd->typed_args[targc] = NULL;
    cmd->typed_argc = targc;
    if (argc > 0) cmd->name = strdup(cmd->args[0]);
    free(buf);
    return cmd;
}

cmd_group_t* parse_segment(const char *orig) {
    char *seg = strdup(orig);
    char *trim = trim_whitespace(seg);
    int background = 0;
    int len = strlen(trim);
    if (len>0 && trim[len-1]=='&') {
        background = 1;
        trim[len-1] = '\0';
        trim = trim_whitespace(trim);
    }
    int n;
    char **parts = split_by_pipe(trim, &n);
    cmd_group_t *grp = calloc(1, sizeof(*grp));
    grp->cmd_count = n;
    grp->background = background;
    grp->commands = calloc(n, sizeof(atomic_cmd_t*));
    for (int i = 0; i < n; i++) {
        grp->commands[i] = parse_atomic_cmd(parts[i]);
        free(parts[i]);
    }
    free(parts);
    free(seg);
    return grp;
}

shell_cmd_t* parse_command(const char *input) {
    int m;
    char **segs = split_by_semicolon(input, &m);
    shell_cmd_t *shell = calloc(1, sizeof(*shell));
    shell->group_count = m;
    shell->groups = calloc(m, sizeof(cmd_group_t*));
    for (int i = 0; i < m; i++) {
        shell->groups[i] = parse_segment(segs[i]);
        free(segs[i]);
    }
    free(segs);
    return shell;
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
void free_atomic_cmd(atomic_cmd_t *cmd) {
    if (!cmd) return;
    free(cmd->name);
    free(cmd->input_file);
    free(cmd->output_file);
    
    // Free multiple redirection arrays
    for (int i = 0; i < cmd->input_count; i++) {
        free(cmd->input_files[i]);
    }
    free(cmd->input_files);
    
    for (int i = 0; i < cmd->output_count; i++) {
        free(cmd->output_files[i]);
    }
    free(cmd->output_files);
    free(cmd->output_append);
    
    for (int i = 0; cmd->args && cmd->args[i]; i++) free(cmd->args[i]);
    for (int i = 0; cmd->typed_args && cmd->typed_args[i]; i++) free(cmd->typed_args[i]);
    free(cmd->args);
    free(cmd->typed_args);
    free(cmd);
}

void free_cmd_group(cmd_group_t *grp) {
    if (!grp) return;
    for (int i = 0; i < grp->cmd_count; i++)
        free_atomic_cmd(grp->commands[i]);
    free(grp->commands);
    free(grp);
}

void free_shell_cmd(shell_cmd_t *shell) {
    if (!shell) return;
    for (int i = 0; i < shell->group_count; i++)
        free_cmd_group(shell->groups[i]);
    free(shell->groups);
    free(shell);
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
