#ifndef MY_SIGNAL_H
#define MY_SIGNAL_H

#include <sys/types.h>

// Global variables for signal handling
extern pid_t foreground_pid;
extern int foreground_job_id;

// Function declarations
void setup_signal_handlers(void);
void sigint_handler(int sig);
void sigtstp_handler(int sig);
void set_foreground_process(pid_t pid, int job_id);
void clear_foreground_process(void);

#endif
