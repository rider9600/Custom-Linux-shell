#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../include/history.h"
#define MAX_HISTORY 15
#define MAX_CMD_LEN 1024
#define HISTORY_FILE ".myshell_history"
static char history[MAX_HISTORY][MAX_CMD_LEN];
static int history_count = 0;
static int history_start = 0;
static char history_file_path[1024];

// Forward declarations
static void get_history_file_path();
static void load_history_from_file();
static void save_history_to_file();
void init_history() // makes historycount and start=0;
{
    history_count = 0;
    history_start = 0;
    load_history_from_file(); // Load existing history from file
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
void add_to_history(const char *command) // Add command to history
{
    if (history_count > 0) // Check if previous command is identical
    {
        int last_idx = (history_start + history_count - 1) % MAX_HISTORY;
        if (strcmp(history[last_idx], command) == 0)
        {
            return;
        }
    }
    if (history_count < MAX_HISTORY) // Add command to history
    {
        strcpy(history[history_count], command); // Still have space, add at the end
        history_count++;
    }
    else // Buffer is full, overwrite oldest (circular buffer)
    {
        strcpy(history[history_start], command);
        history_start = (history_start + 1) % MAX_HISTORY;
    }

    save_history_to_file(); // Save updated history to file
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
void print_history(void) // Print history (oldest to newest)
{
    for (int i = 0; i < history_count; i++)
    {
        int idx = (history_start + i) % MAX_HISTORY;
        printf("%s\n", history[idx]);
    }
}
void clear_history(void) // Clear history
{
    history_count = 0;
    history_start = 0;
    get_history_file_path();
    FILE *file = fopen(history_file_path, "w");
    if (file)
    {
        fclose(file); // Creates empty file
    }
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
char *get_history_command(int index) // Get history command at index (1-indexed, newest to oldest)
{
    if (index < 1 || index > history_count)
    {
        return NULL;
    }

    int idx = (history_start + history_count - index) % MAX_HISTORY; // Convert 1-indexed newest-to-oldest to array index
    return history[idx];
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
int is_log_command(const char *command) // Check if command is a log command
{
    return strncmp(command, "log", 3) == 0 && (command[3] == '\0' || command[3] == ' ');
}
static void get_history_file_path()
{
    const char *home = getenv("HOME");
    if (home)
    {
        snprintf(history_file_path, sizeof(history_file_path), "%s/%s", home, HISTORY_FILE);
    }
    else
    {
        snprintf(history_file_path, sizeof(history_file_path), "%s", HISTORY_FILE);
    }
}
// Load history from file
static void load_history_from_file()
{
    get_history_file_path();
    FILE *file = fopen(history_file_path, "r");
    if (!file)
    {
        return; // File doesn't exist yet, that's okay
    }
    char line[MAX_CMD_LEN];
    while (fgets(line, sizeof(line), file) && history_count < MAX_HISTORY)
    {
        // Remove trailing newline
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) > 0)
        {
            strcpy(history[history_count], line);
            history_count++;
        }
    }
    fclose(file);
}
// Save history when shell exits
void save_history_on_exit(void)
{
    save_history_to_file();
}
// Save current history to file
static void save_history_to_file()
{
    get_history_file_path();

    FILE *file = fopen(history_file_path, "w");
    if (!file)
    {
        return;
    }
    for (int i = 0; i < history_count; i++)
    {
        int idx = (history_start + i) % MAX_HISTORY;
        fprintf(file, "%s\n", history[idx]);
    }
    fclose(file);
}
