#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include<sys/wait.h>
#include "../include/prompt.h"
#include "../include/parser.h"                                          // For syntax validation only
#include "../include/command_structures.h"                              // For new data structures
#include "../include/executor.h"                                        // For execution functions
#include "../include/history.h"
#include "../include/background.h"                                      // For signal setup
#include "../include/activities.h"
#include "../include/job_control.h"
#include "../include/my_signals.h"
int main()
{
    
    init_shell_dirs();                        // Initialize pwd,cwd,hwd in prompt.c
    init_history();                           //init history for log command for history.c
    init_process_list();                      //stores process in form of linked list and in activities.c
    init_job_control();                       //initializing jobs in linked list and in job_control.c NULL,1 for next job id=1
    setup_signal_handlers();                  //for sending signal to fg for ctrcl-c and ctrl-Z stopand resume without terminating shell
    setup_background_handlers();              // Initialize background job tracking (Part D.2)
    char line[1024];
    while(1)
    { 
        cleanup_finished_jobs();              //Clean up finished jobs and required exit status
        cleanup_terminated_processes();       //cleaning up process and required exit status
        reap_background_jobs();               // Check for completed background processes (Part D.2)
        display_prompt();                     //for displaying prompts
        if(fgets(line, sizeof(line), stdin) == NULL) // Read input (handles Ctrl-D)
        {
            printf("logout\n");
            save_history_on_exit();                                   // Save history before exiting
            cleanup_finished_jobs();                                          // Clean up all child processes before exiting (Part E requirement)          
            // Send SIGKILL to all remaining child processes
            kill_all_processes();
            
            // Reap remaining processes
            pid_t pid;
            int status;
            while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
                // Processes cleaned up automatically
            }
            
            break;
        }
        line[strcspn(line, "\n")] = '\0';                         // Remove trailing  newline
        if (strlen(line) == 0)                                    // Skip empty lines
        {
            continue;
        }
        if(!parse_shell_cmd(line))                                // Phase 1: Validate syntax using original parser
        {
            printf("Invalid Syntax!\n");
            continue;
        }
        shell_cmd_t *shell_command = parse_command(line);         // Phase 2: Parse into data structures using new parser
        if (!shell_command)
        {
            printf("Invalid Syntax!\n");                          //this should be avoided but it can happen sometime have to look into this
            continue;
        }
        if (!is_log_command(line))                                // Add to history (exclude log commands)
        {
            add_to_history(line);
        }
        execute_sequential(shell_command);                        // Phase 3: Execute the structured command
        free_shell_cmd(shell_command);                            // Phase 4: Cleanup
    }
    
    return 0;
}
