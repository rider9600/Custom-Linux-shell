#ifndef JOB_CONTROL_H
#define JOB_CONTROL_H

#include <sys/types.h>
#include "activities.h"

// Job structure
typedef struct job {
    int job_id;
    pid_t pid;
    char *command_string;
    proc_state_t state;
    struct job *next;
} job_t;

// Function declarations
void init_job_control(void);
int add_job(pid_t pid, const char *command_string, proc_state_t state);
void remove_job(int job_id);
job_t* get_job(int job_id);
job_t* get_most_recent_job(void);
void update_job_state(pid_t pid, proc_state_t new_state);
void cleanup_finished_jobs(void);

int handle_fg(char **args, int arg_count);
int handle_bg(char **args, int arg_count);

#endif
