
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <dirent.h>
#include <sys/stat.h>
#include "../include/builtin.h"
#include "../include/prompt.h"
#include "../include/history.h"
#include "../include/parser.h"
#include "../include/command_structures.h"
#include "../include/executor.h"
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
void extract_command_tokens(const char *input, char **args, int *arg_count)             // Function to extract command tokens from parsed input
{
    *arg_count = 0;
    char *input_copy = strdup(input);
    char *token = strtok(input_copy, " \t");
    while (token != NULL && *arg_count < 100)
    {
        args[*arg_count] = strdup(token);
        (*arg_count)++;
        token = strtok(NULL, " \t");
    }
    free(input_copy);
}
void free_command_tokens(char **args, int arg_count)                                        // Function to free command tokens
{
    for (int i = 0; i < arg_count; i++)
    {
        free(args[i]);
    }
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
static int compare_entries(const void *a, const void *b)                                   // Compare function for qsort to sort directory entries lexicographically
{
    return strcmp(*(const char **)a, *(const char **)b);
}
int handle_hop(char **args, int arg_count)
{
       char start_dir[PATH_MAX];
    if (getcwd(start_dir, sizeof(start_dir)) == NULL)
    {
        return 0;
    }
    char old_prev_dir[PATH_MAX];
    strcpy(old_prev_dir, get_prev_dir());
    int directory_changed = 0; 
    if (arg_count == 1)
    {
        if (change_dir_only(get_home_dir()))
        {
            directory_changed = 1;
        }
        else
        {
            printf("No such directory!\n");
            return 0;
        }
    }
    else
    {
        for (int i = 1; i < arg_count; i++)
        {
            char *arg = args[i];
            char target_dir[PATH_MAX];
            int should_change = 1; 
            if (strcmp(arg, "~") == 0)
            {
                strcpy(target_dir, get_home_dir());
            }
            else if (strcmp(arg, ".") == 0)
            {
                should_change = 0;
            }
            else if (strcmp(arg, "..") == 0)
            {
                char current_path[PATH_MAX];
                if (getcwd(current_path, sizeof(current_path)) == NULL) 
                {
                    printf("No such directory!\n");
                    return 0;
                }
                if (strcmp(current_path, "/") == 0) 
                {
                   
                    should_change = 0;
                } else {
                    strcpy(target_dir, "..");
                }
            }
            else if (strcmp(arg, "-") == 0)
            {
                if (strlen(old_prev_dir) == 0)
                {
                    should_change = 0;
                }
                else
                {
                    strcpy(target_dir, old_prev_dir);
                }
            }
            else
            {
                strcpy(target_dir, arg);
            }
            if (should_change)
            {
                if (!change_dir_only(target_dir))
                {
                    printf("No such directory!\n");
                    return 0;
                }
                directory_changed = 1;
            }
        }
    }
    if (directory_changed)
    {
        set_prev_dir(start_dir);
    }
    return 1;
}
//------------------------------------------------------llmcode start here------------------------------------------------------------------------------------------
int handle_reveal(char **args, int arg_count)
{
    int show_hidden = 0;
    int line_format = 0;
    char target_dir[PATH_MAX];
    int dir_specified = 0;
    for (int i = 1; i < arg_count; i++)
    {
        if (strcmp(args[i], "-") == 0) {
           
            if (dir_specified) 
            {
                printf("reveal: Invalid Syntax!\n");
                return 0;
            }
            dir_specified = 1;
            if (strlen(get_prev_dir()) == 0) 
            {
                printf("No such directory!\n");
                return 0;
            }
            strcpy(target_dir, get_prev_dir());
        }
        else if (args[i][0] == '-')
        {
            for (int j = 1; args[i][j] != '\0'; j++)
            {
                if (args[i][j] == 'a')
                {
                    show_hidden = 1;
                }
                else if (args[i][j] == 'l')
                {
                    line_format = 1;
                }
                else
                {
                    printf("reveal: Invalid Syntax!\n");
                    return 0;
                }
            }
        }
        else
        {
            if (dir_specified)
            {
                printf("reveal: Invalid Syntax!\n");
                return 0;
            }
            dir_specified = 1;
            if (strcmp(args[i], "~") == 0)
            {
                strcpy(target_dir, get_home_dir());
            }
            else if (strcmp(args[i], ".") == 0)
            {
                strcpy(target_dir, get_current_dir());
            }
            else if (strcmp(args[i], "..") == 0)
            {
                snprintf(target_dir, PATH_MAX, "%s/..", get_current_dir());
            }
            else
            {
                strcpy(target_dir, args[i]);
            }
        }
    }
    if (!dir_specified)
    {
        strcpy(target_dir, get_current_dir());
    }
    DIR *dir = opendir(target_dir);
    if (!dir)
    {
        printf("No such directory!\n");
        return 0;
    }
    char **entries = malloc(sizeof(char *) * 1000);
    if (!entries)
    {
        closedir(dir);
        fprintf(stderr, "Memory allocation failure\n");
        return 0;
    }
    int entry_count = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && entry_count < 1000)
    {
        if (!show_hidden &&
            (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0))
        {
            continue;
        }
        if (!show_hidden && entry->d_name[0] == '.')
        {
            continue;
        }
        entries[entry_count] = strdup(entry->d_name);
        if (!entries[entry_count])
        {
            for (int k = 0; k < entry_count; k++)
            {
                free(entries[k]);
            }
            free(entries);
            closedir(dir);
            fprintf(stderr, "Memory allocation failure\n");
            return 0;
        }
        entry_count++;
    }
    closedir(dir);
    qsort(entries, entry_count, sizeof(char *), compare_entries);
    if (line_format)
    {
        for (int i = 0; i < entry_count; i++)
        {
            printf("%s\n", entries[i]);
        }
    }
    else
    {
        for (int i = 0; i < entry_count; i++)
        {
            printf("%s", entries[i]);
            if (i < entry_count - 1)
            {
                printf(" ");
            }
        }
        if (entry_count > 0)
        {
            printf("\n");
        }
    }
    for (int i = 0; i < entry_count; i++)
    {
        free(entries[i]);
    }
    free(entries);
    return 1;
}
int handle_log(char **args, int arg_count)
{
    if (arg_count == 1)
    {
        print_history();
        return 1;
    }
    else if (arg_count == 2 && strcmp(args[1], "purge") == 0)
    {
        clear_history();
        return 1;
    }
    else if (arg_count == 3 && strcmp(args[1], "execute") == 0)
    {
        int index = atoi(args[2]);
        if (index <= 0 && strcmp(args[2], "0") != 0)
        {
            printf("log: Invalid Syntax!\n");
            return 0;
        }
        char *cmd = get_history_command(index);
        if (cmd != NULL)
        {
            if (!parse_shell_cmd(cmd))
            {
                printf("Invalid Syntax!\n");
                return 0;
            }
            shell_cmd_t *shell_command = parse_command(cmd);
            if (!shell_command)
            {
                printf("Invalid Syntax!\n");
                return 0;
            }
            execute_sequential(shell_command);
            free_shell_cmd(shell_command);
            return 1;
        }
        else
        {
            printf("No such command at index %d\n", index);
            return 0;
        }
    }
    printf("log: Invalid Syntax!\n");
    return 0;
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
int handle_echo(char **args, int arg_count)
{
    for (int i = 1; i < arg_count; i++)
    {
        printf("%s", args[i]);
        if (i < arg_count - 1)
        {
            printf(" ");
        }
    }
    printf("\n");
    return 1;
}
int is_builtin_command(const char *cmd) {
    return (strcmp(cmd, "hop") == 0 || strcmp(cmd, "reveal") == 0 ||   strcmp(cmd, "log") == 0 || strcmp(cmd, "activities") == 0 || strcmp(cmd, "ping") == 0 || strcmp(cmd, "fg") == 0 || 
            strcmp(cmd, "bg") == 0 || strcmp(cmd, "echo") == 0);
}
