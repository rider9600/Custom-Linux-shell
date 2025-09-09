#include "builtin.h"
#include "prompt.h"
#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <dirent.h>
#include <sys/stat.h>
// Function to extract command tokens from parsed input
void extract_command_tokens(const char *input, char **args, int *arg_count)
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

// Function to free command tokens
void free_command_tokens(char **args, int arg_count)
{
    for (int i = 0; i < arg_count; i++)
    {
        free(args[i]);
    }
}
// Compare function for qsort to sort directory entries lexicographically
static int compare_entries(const void *a, const void *b)
{
    return strcmp(*(const char **)a, *(const char **)b);
}

// Handle the hop command - change directory
int handle_hop(char **args, int arg_count)
{
    // If just "hop" with no arguments, go to home directory
    if (arg_count == 1)
    {
        if (update_cwd(get_home_dir()))
        {
            return 1;
        }
        else
        {
            printf("No such directory!\n");
            return 0;
        }
    }

    // Process each argument sequentially
    for (int i = 1; i < arg_count; i++)
    {
        char *arg = args[i];
        char target_dir[PATH_MAX];

        if (strcmp(arg, "~") == 0)
        {
            // Home directory
            strcpy(target_dir, get_home_dir());
        }
        else if (strcmp(arg, ".") == 0)
        {
            // Current directory - do nothing
            continue;
        }
        else if (strcmp(arg, "..") == 0)
        {
            // Parent directory
            strcpy(target_dir, "..");
        }
        else if (strcmp(arg, "-") == 0)
        {
            // Previous directory
            if (strlen(get_prev_dir()) == 0)
            {
                // No previous directory known, skip
                continue;
            }
            strcpy(target_dir, get_prev_dir());
        }
        else
        {
            // Regular path (relative or absolute)
            strcpy(target_dir, arg);
        }

        // Skip "." and handle directory change
        if (strcmp(arg, ".") != 0)
        {
            if (!update_cwd(target_dir))
            {
                printf("No such directory!\n");
                return 0;
            }
        }
    }

    return 1;
}

// Handle the reveal command - list directory contents
int handle_reveal(char **args, int arg_count)
{
    int show_hidden = 0;
    int line_format = 0;
    char target_dir[PATH_MAX];
    int dir_specified = 0;

    // Parse arguments
    for (int i = 1; i < arg_count; i++)
    {
        if (args[i][0] == '-')
        {
            // Parse flags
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
            // Directory argument
            if (dir_specified)
            {
                // Only one directory argument allowed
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
            else if (strcmp(args[i], "-") == 0)
            {
                if (strlen(get_prev_dir()) == 0)
                {
                    printf("No such directory!\n");
                    return 0;
                }
                strcpy(target_dir, get_prev_dir());
            }
            else
            {
                strcpy(target_dir, args[i]);
            }
        }
    }

    // Default to current directory if no directory specified
    if (!dir_specified)
    {
        strcpy(target_dir, get_current_dir());
    }

    // Open directory
    DIR *dir = opendir(target_dir);
    if (!dir)
    {
        printf("No such directory!\n");
        return 0;
    }

    // Allocate memory for directory entries
    char **entries = malloc(sizeof(char *) * 1000);
    if (!entries)
    {
        closedir(dir);
        fprintf(stderr, "Memory allocation failure\n");
        return 0;
    }

    // Read directory entries
    int entry_count = 0;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL && entry_count < 1000)
    {
        // Skip "." and ".." if -a flag not set
        if (!show_hidden &&
            (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0))
        {
            continue;
        }

        // Skip hidden files if -a flag not set
        if (!show_hidden && entry->d_name[0] == '.')
        {
            continue;
        }

        // Store entry
        entries[entry_count] = strdup(entry->d_name);
        if (!entries[entry_count])
        {
            // Free previously allocated entries on failure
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

    // Sort entries lexicographically
    qsort(entries, entry_count, sizeof(char *), compare_entries);

    // Print entries
    if (line_format)
    {
        // Line format (-l flag)
        for (int i = 0; i < entry_count; i++)
        {
            printf("%s\n", entries[i]);
        }
    }
    else
    {
        // Regular format (space-separated)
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

    // Free allocated memory
    for (int i = 0; i < entry_count; i++)
    {
        free(entries[i]);
    }
    free(entries);

    return 1;
}
// Handle the log command - command history management
int handle_log(char **args, int arg_count, char *input_line)
{
    if (arg_count == 1)
    {
        // No arguments - print history
        print_history();
        return 1;
    }
    else if (arg_count == 2 && strcmp(args[1], "purge") == 0)
    {
        // Purge command - clear history
        clear_history();
        return 1;
    }
    else if (arg_count == 3 && strcmp(args[1], "execute") == 0)
    {
        // Execute command - get command at given index
        int index = atoi(args[2]);
        char *cmd = get_history_command(index);

        if (cmd != NULL)
        {
            // Tokenize the fetched command
            char *args2[100];
            int arg_count2;
            extract_command_tokens(cmd, args2, &arg_count2);

            if (arg_count2 > 0)
            {
                if (is_builtin_command(args2[0]))
                {
                    // Directly handle builtins here
                    if (strcmp(args2[0], "hop") == 0)
                    {
                        handle_hop(args2, arg_count2);
                    }
                    else if (strcmp(args2[0], "reveal") == 0)
                    {
                        handle_reveal(args2, arg_count2);
                    }
                    else if (strcmp(args2[0], "log") == 0)
                    {
                        // nested log is allowed, but no re-store
                        handle_log(args2, arg_count2, cmd);
                    }
                }
                else
                {
                    // External command placeholder
                    printf("Command not found!\n");
                }
            }

            free_command_tokens(args2, arg_count2);
            return 1; // No need to re-run main loop
        }
        else
        {
            printf("No such command at index %d\n", index);
            return 0;
        }
    }
    return 10;
}

// Check if a command is a builtin comman
// Check if a command is a builtin command
int is_builtin_command(const char *cmd)
{
    return (strcmp(cmd, "hop") == 0 ||
            strcmp(cmd, "reveal") == 0 ||
            strcmp(cmd, "log") == 0);
}
