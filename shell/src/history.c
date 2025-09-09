#include "history.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define MAX_HISTORY 15
#define MAX_CMD_LEN 1024
static char history[MAX_HISTORY][MAX_CMD_LEN];
static int history_count = 0;
static int history_start = 0;
void init_history()                                               //makes historycount and start=0;
{
    history_count = 0;
    history_start = 0;
}
void add_to_history(const char *command)                          // Add command to history
{
    if (history_count > 0)                                        // Check if previous command is identical
    {
        int last_idx = (history_start + history_count - 1) % MAX_HISTORY;
        if(strcmp(history[last_idx], command) == 0) 
        {
            return;
        }
    }
    if(history_count < MAX_HISTORY)                                // Add command to history 
    {
        strcpy(history[history_count], command);                    // Still have space, add at the end
        history_count++;
    }
    else                                                           // Buffer is full, overwrite oldest (circular buffer)
    {
        strcpy(history[history_start], command);
        history_start = (history_start + 1) % MAX_HISTORY;
    }
}
void print_history(void)                                          // Print history (oldest to newest)
{
    for (int i = 0; i < history_count; i++) 
    {
        int idx = (history_start + i) % MAX_HISTORY;
        printf("%s\n", history[idx]);
    }
}
void clear_history(void)                                          // Clear history
{
    history_count = 0;
    history_start = 0;
}
char *get_history_command(int index)                              // Get history command at index (1-indexed, newest to oldest)
{
    if (index < 1 || index > history_count) 
    {
        return NULL;
    }
    
    int idx = (history_start + history_count - index) % MAX_HISTORY; // Convert 1-indexed newest-to-oldest to array index
    return history[idx];
}
int is_log_command(const char *command)                          // Check if command is a log command                                     
{
    return strncmp(command, "log", 3) == 0 && (command[3] == '\0' || command[3] == ' ');
}
