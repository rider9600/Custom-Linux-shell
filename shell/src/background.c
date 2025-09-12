#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>
#include "../include/activities.h"
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
static process_entry_t *process_list_head = NULL;
void init_process_list(void) 
{
    process_list_head = NULL;
}


void add_process(pid_t pid, const char *command_name, proc_state_t state) {
    process_entry_t *new_entry = malloc(sizeof(process_entry_t));
    if (!new_entry) {
        perror("malloc failed");
        return;
    }
    
    new_entry->pid = pid;
    new_entry->command_name = strdup(command_name);
    new_entry->state = state;
    new_entry->next = process_list_head;
    process_list_head = new_entry;
}


void remove_process(pid_t pid) {
    process_entry_t **current = &process_list_head;


    while (*current) {
        if ((*current)->pid == pid) {
            process_entry_t *to_remove = *current;
            *current = (*current)->next;


            free(to_remove->command_name);
            free(to_remove);
            return;
        }
        current = &(*current)->next;
    }
}


void update_process_state(pid_t pid, proc_state_t new_state) {
    process_entry_t *current = process_list_head;
    
    while (current) {
        if (current->pid == pid) {
            current->state = new_state;
            return;
        }
        current = current->next;
    }
}


void cleanup_terminated_processes(void) 
{
    int status;
    pid_t pid;


    // Reap all finished children without blocking
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) 
    {
        // Look up process before removing (for printing)
        process_entry_t *current = process_list_head;
        while (current) {
            if (current->pid == pid) {
                if (WIFEXITED(status)) {
                    printf("%s with pid %d exited normally\n", 
                           current->command_name, pid);
                } else if (WIFSIGNALED(status)) {
                    printf("%s with pid %d exited abnormally\n", 
                           current->command_name, pid);
                }
                break;
            }
            current = current->next;
        }


        // Remove from list after reporting
        remove_process(pid);
    }
}


// Comparison function for sorting
static int compare_processes(const void *a, const void *b) {
    const process_entry_t *proc_a = *(const process_entry_t **)a;
    const process_entry_t *proc_b = *(const process_entry_t **)b;
    return strcmp(proc_a->command_name, proc_b->command_name);
}


int handle_activities(char **args, int arg_count) {
    if (arg_count != 1) {
        printf("activities: Invalid Syntax!\n");
        return 0;
    }
    
    // Clean up terminated processes first
    cleanup_terminated_processes();
    
    // Count processes
    int count = 0;
    process_entry_t *current = process_list_head;
    while (current) {
        count++;
        current = current->next;
    }
    
    if (count == 0) {
        return 1; // No processes to display
    }
    
    // Create array for sorting
    process_entry_t **proc_array = malloc(count * sizeof(process_entry_t *));
    if (!proc_array) {
        perror("malloc failed");
        return 0;
    }
    
    // Fill array
    current = process_list_head;
    for (int i = 0; i < count; i++) {
        proc_array[i] = current;
        current = current->next;
    }
    
    // Sort lexicographically by command name
    qsort(proc_array, count, sizeof(process_entry_t *), compare_processes);
    
    // Print sorted processes
    for (int i = 0; i < count; i++) {
        const char *state_str = (proc_array[i]->state == PROC_RUNNING) ? "Running" : "Stopped";
        printf("[%d] : %s - %s\n", proc_array[i]->pid, proc_array[i]->command_name, state_str);
    }
    
    free(proc_array);
    return 1;
}


// Kill all remaining processes on shell exit (for Ctrl-D)
void kill_all_processes(void) {
    process_entry_t *current = process_list_head;
    while (current) {
        kill(current->pid, SIGKILL);
        current = current->next;
    }
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
