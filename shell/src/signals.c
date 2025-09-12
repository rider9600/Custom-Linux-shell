#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include <signal.h>
#include<string.h>
#include <unistd.h>
#include <stdio.h>
#include "../include/my_signals.h"
#include "../include/job_control.h"
#include "../include/activities.h"
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
pid_t foreground_pid = 0;
int foreground_job_id = 0;

void set_foreground_process(pid_t pid,int jid){ foreground_pid=pid; foreground_job_id=jid; }
void clear_foreground_process(void){ foreground_pid=0; foreground_job_id=0; }

 void sigint_handler(int sig) 
{

    if (foreground_pid>0) kill(-foreground_pid, SIGINT);
}

 void sigtstp_handler(int sig) 
{
    if (foreground_pid>0) {
        kill(-foreground_pid, SIGTSTP);
        if (foreground_job_id>0) {
            // Get the job to print command name
            extern job_t* get_job(int job_id);
            job_t* job = get_job(foreground_job_id);
            update_job_state(foreground_pid, PROC_STOPPED);
            if (job) {
                printf("\n[%d] Stopped %s\n", foreground_job_id, job->command_string);
            } else {
                printf("\n[%d] Stopped\n", foreground_job_id);
            }
        }
        clear_foreground_process();
    }
}

void setup_signal_handlers(void) 
{
    struct sigaction sa;
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);

    sa.sa_handler = sigtstp_handler;
    sigaction(SIGTSTP,&sa,NULL);
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
