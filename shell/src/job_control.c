#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sys/signal.h>
#include "../include/job_control.h"
static job_t *job_list_head = NULL;
static int next_job_id = 1;
void init_job_control(void) 
{
    job_list_head = NULL;
    next_job_id = 1;
}

int add_job(pid_t pid, const char *command_string, proc_state_t state) 
{
    job_t *new_job = malloc(sizeof(job_t));
    if (!new_job) {
        perror("malloc failed");
        return -1;
    }
    
    new_job->job_id = next_job_id++;
    new_job->pid = pid;
    new_job->command_string = strdup(command_string);
    new_job->state = state;
    new_job->next = job_list_head;
    job_list_head = new_job;
    
    return new_job->job_id;
}

void remove_job(int job_id) {
    job_t **current = &job_list_head;
    
    while (*current) {
        if ((*current)->job_id == job_id) {
            job_t *to_remove = *current;
            *current = (*current)->next;
            free(to_remove->command_string);
            free(to_remove);
            return;
        }
        current = &(*current)->next;
    }
}

job_t* get_job(int job_id) {
    job_t *current = job_list_head;
    
    while (current) {
        if (current->job_id == job_id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

job_t* get_most_recent_job(void) {
    return job_list_head; // Most recent is at head
}

void update_job_state(pid_t pid, proc_state_t new_state) {
    job_t *current = job_list_head;
    
    while (current) {
        if (current->pid == pid) {
            current->state = new_state;
            return;
        }
        current = current->next;
    }
}

void cleanup_finished_jobs(void) 
{
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) 
    {
        // Find and remove the job
        job_t **current = &job_list_head;
        while (*current) {
            if ((*current)->pid == pid) 
            {
                job_t *to_remove = *current;
                 // 🔹 print before freeing
                if (WIFEXITED(status)) 
                {
                    printf("%s with pid %d exited normally\n", 
                           to_remove->command_string, pid);
                } else if (WIFSIGNALED(status)) 
                {
                    printf("%s with pid %d exited abnormally\n", 
                           to_remove->command_string, pid);
                }
                *current = (*current)->next;
                free(to_remove->command_string);
                free(to_remove);
                break;
            }
            current = &(*current)->next;
        }
    }
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------

int handle_fg(char **args, int arg_count) {
    job_t *job;
    
    if (arg_count == 1) 
    {
        // No job number provided, use most recent
        job = get_most_recent_job();
        if (!job) 
        {
            printf("No such job\n");
            return 0;
        }
    } else if (arg_count == 2) {
        // Job number provided
        int job_id = atoi(args[1]);
        job = get_job(job_id);
        if (!job) {
            printf("No such job\n");
            return 0;
        }
    } else {
        printf("fg: Invalid Syntax!\n");
        return 0;
    }
    
    // Print the command being brought to foreground
    printf("%s\n", job->command_string);
    
    // If job is stopped, send SIGCONT
    if (job->state == PROC_STOPPED) {
        kill(job->pid, SIGCONT);
    }
    
    // Wait for the job to complete or stop
    int status;
    waitpid(job->pid, &status, WUNTRACED);
    
    if (WIFSTOPPED(status)) {
        // Job was stopped, update state
        job->state = PROC_STOPPED;
        printf("[%d] Stopped %s\n", job->job_id, job->command_string);
    } else {
        // Job finished, remove it
        remove_job(job->job_id);
    }
    
    return 1;
}

int handle_bg(char **args, int arg_count) {
    job_t *job;
    
    if (arg_count == 1) {
        // No job number provided, use most recent
        job = get_most_recent_job();
        if (!job) {
            printf("No such job\n");
            return 0;
        }
    } else if (arg_count == 2) {
        // Job number provided
        int job_id = atoi(args[1]);
        job = get_job(job_id);
        if (!job) {
            printf("No such job\n");
            return 0;
        }
    } else {
        printf("bg: Invalid Syntax!\n");
        return 0;
    }
    
    // Check if job is already running
    if (job->state == PROC_RUNNING) {
        printf("Job already running\n");
        return 0;
    }
    
    // Resume the job
    kill(job->pid, SIGCONT);
    job->state = PROC_RUNNING;
    
    printf("[%d] %s &\n", job->job_id, job->command_string);
    return 1;
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
