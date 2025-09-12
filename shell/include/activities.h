#ifndef ACTIVITIES_H
#define ACTIVITIES_H
#include <sys/types.h>
typedef enum                 // Process state enumeration
{
    PROC_RUNNING,
    PROC_STOPPED
} proc_state_t;
typedef struct process_entry   // Process entry structure
{
    pid_t pid;
    char *command_name;
    proc_state_t state;
    struct process_entry *next;
} process_entry_t;

// Function declarations
void init_process_list(void);
void add_process(pid_t pid, const char *command_name, proc_state_t state);
void remove_process(pid_t pid);
void update_process_state(pid_t pid, proc_state_t new_state);
void cleanup_terminated_processes(void);
int handle_activities(char **args, int arg_count);
void kill_all_processes(void);

#endif
