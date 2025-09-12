#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>

#include "../include/command_structures.h"
#include "../include/executor.h"
#include "../include/background.h"
#include "../include/builtin.h" // declares handle_hop, handle_reveal, handle_log
#include "../include/redirection.h" // declares setup_input_redirection, setup_output_redirection

// Include the new Part E headers
#include "../include/activities.h"
#include "../include/ping_cmd.h"
#include "../include/job_control.h"
#include "../include/my_signals.h"
static char* reconstruct_command_string(cmd_group_t *grp) {
    char *result = malloc(1024); // Allocate buffer
    result[0] = '\0'; // Start with empty string
    
    for (int i = 0; i < grp->cmd_count; i++) {
        atomic_cmd_t *cmd = grp->commands[i];
        
        // Add command name and args
        for (int j = 0; cmd->args[j]; j++) {
            if (strlen(result) > 0) strcat(result, " ");
            strcat(result, cmd->args[j]);
        }
        
        // Add redirections
        if (cmd->input_file) {
            strcat(result, " < ");
            strcat(result, cmd->input_file);
        }
        
        if (cmd->output_file) {
            strcat(result, cmd->append_output ? " >> " : " > ");
            strcat(result, cmd->output_file);
        }
        
        // Add pipe separator (except for last command)
        if (i < grp->cmd_count - 1) {
            strcat(result, " | ");
        }
    }
    
    // Add background indicator
    if (grp->background) {
        strcat(result, " &");
    }
    
    return result;
}

// Detect whether name is a built-in (UPDATED for Part E)
int is_builtin(const char *name) {
    return name && (
        strcmp(name, "hop") == 0 ||
        strcmp(name, "reveal") == 0 ||
        strcmp(name, "log") == 0 ||
        strcmp(name, "activities") == 0 ||
        strcmp(name, "ping") == 0 ||
        strcmp(name, "fg") == 0 ||
        strcmp(name, "bg") == 0 ||
        strcmp(name, "echo") == 0
    );
}

// Dispatch to the appropriate built-in handler (UPDATED for Part E)
int exec_builtin(atomic_cmd_t *cmd) {
    // Count args properly
    int argc = 0;
    if (cmd->args) {
        while (cmd->args[argc]) argc++;
    }
    
    if (strcmp(cmd->name, "hop") == 0) {
        return handle_hop(cmd->args, argc);
    }
    
    if (strcmp(cmd->name, "reveal") == 0) {
        return handle_reveal(cmd->args, argc);
    }
    
    if (strcmp(cmd->name, "log") == 0) {
        return handle_log(cmd->args, argc);
    }
    
    // NEW Part E commands
    if (strcmp(cmd->name, "activities") == 0) {
        return handle_activities(cmd->args, argc);
    }
    
    if (strcmp(cmd->name, "ping") == 0) {
        return handle_ping(cmd->args, argc);
    }
    
    if (strcmp(cmd->name, "fg") == 0) {
        return handle_fg(cmd->args, argc);
    }
    
    if (strcmp(cmd->name, "bg") == 0) {
        return handle_bg(cmd->args, argc);
    }
    
    if (strcmp(cmd->name, "echo") == 0) {
        return handle_echo(cmd->args, argc);
    }
    
    // Should not reach here
    return 1;
}



int execute_single_command(atomic_cmd_t *cmd) 
{
    if (!cmd || !cmd->name) 
    {
        fprintf(stderr, "Invalid command!\n");
        return 1;
    }
    if (is_builtin(cmd->name))                       // Built-ins run in main process 
    {
        // Save original stdout/stdin for restoration
        int saved_stdout = -1, saved_stdin = -1;
        int result = 1;
        
        // Handle output redirection for builtins
        if (cmd->output_count > 0) {
            saved_stdout = dup(STDOUT_FILENO);
            if (saved_stdout < 0) {
                perror("dup stdout");
                return 1;
            }
            if (setup_multiple_output_redirections(cmd->output_files, cmd->output_append, cmd->output_count) < 0) {
                close(saved_stdout);
                return 1;
            }
        } else if (cmd->output_file) {
            saved_stdout = dup(STDOUT_FILENO);
            if (saved_stdout < 0) {
                perror("dup stdout");
                return 1;
            }
            if (setup_output_redirection(cmd->output_file, cmd->append_output) < 0) {
                close(saved_stdout);
                return 1;
            }
        }
        
        // Handle input redirection for builtins
        if (cmd->input_count > 0) {
            saved_stdin = dup(STDIN_FILENO);
            if (saved_stdin < 0) {
                perror("dup stdin");
                if (saved_stdout >= 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                return 1;
            }
            if (setup_multiple_input_redirections(cmd->input_files, cmd->input_count) < 0) {
                close(saved_stdin);
                if (saved_stdout >= 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                return 1;
            }
        } else if (cmd->input_file) {
            saved_stdin = dup(STDIN_FILENO);
            if (saved_stdin < 0) {
                perror("dup stdin");
                if (saved_stdout >= 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                return 1;
            }
            if (setup_input_redirection(cmd->input_file) < 0) {
                close(saved_stdin);
                if (saved_stdout >= 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    close(saved_stdout);
                }
                return 1;
            }
        }
        
        // Execute the builtin
        result = exec_builtin(cmd);
        
        // Restore original stdout/stdin
        if (saved_stdout >= 0) {
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        if (saved_stdin >= 0) {
            dup2(saved_stdin, STDIN_FILENO);
            close(saved_stdin);
        }
        
        return result;
    }
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork failed");
        return 1;
    }
    //------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
    if (pid == 0) { // Child process
        // Create new process group for signal handling
        setpgid(0, 0);
        
        // Handle multiple redirections or fallback to single
        int input_result = 0, output_result = 0;
        
        if (cmd->input_count > 0) {
            input_result = setup_multiple_input_redirections(cmd->input_files, cmd->input_count);
        } else if (cmd->input_file) {
            input_result = setup_input_redirection(cmd->input_file);
        }
        
        if (cmd->output_count > 0) {
            output_result = setup_multiple_output_redirections(cmd->output_files, cmd->output_append, cmd->output_count);
        } else if (cmd->output_file) {
            output_result = setup_output_redirection(cmd->output_file, cmd->append_output);
        }
        
        if (input_result < 0 || output_result < 0) {
            exit(1);
        }
        
        execvp(cmd->name, cmd->args);
        printf("Command not found!\n");
        exit(127);
    }
    
    // Parent: set as foreground process and add to process list
    setpgid(pid, pid); // Ensure process group is set
    
    // Add to activities list
    add_process(pid, cmd->name, PROC_RUNNING);
    
    // Set as foreground process for signal handling
    set_foreground_process(pid, 0);
    
    // Parent waits for child
    int status;
    if (waitpid(pid, &status, WUNTRACED) < 0) {
        perror("waitpid failed");
        clear_foreground_process();
        remove_process(pid);
        return 1;
    }
    
    // Clear foreground process
    clear_foreground_process();
    if (WIFSTOPPED(status))              
    {
        // Process was stopped, add to job list
        char *cmd_str = malloc(256);
        snprintf(cmd_str, 256, "%s", cmd->name);
        int job_id = add_job(pid, cmd_str, PROC_STOPPED);
        update_process_state(pid, PROC_STOPPED);
        printf("[%d] Stopped %s\n", job_id, cmd->name);
        free(cmd_str);
    } else {
        // Process finished, remove from activities
        remove_process(pid);
    }
    
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    //------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
}

// Execute a pipeline in background (no job control)
int execute_pipeline_background(cmd_group_t *grp) {
    int n = grp->cmd_count;
    if (n == 0) return 1;
    
    // Handle single command case
    if (n == 1) {
        atomic_cmd_t *cmd = grp->commands[0];
        
        // Handle redirection
        if (setup_input_redirection(cmd->input_file) < 0 ||
            setup_output_redirection(cmd->output_file, cmd->append_output) < 0) {
            return 1;
        }
        
        if (is_builtin(cmd->name)) {
            return exec_builtin(cmd);
        } else {
            execvp(cmd->name, cmd->args);
            printf("Command not found!\n");
            return 127;
        }
    }
    
    int pipes[2*(n-1)];
    
    // Create all pipes
    for (int i = 0; i < n-1; i++) {
        if (pipe(pipes+2*i) < 0) {
            perror("pipe");
            // Clean up already created pipes
            for (int j = 0; j < i; j++) {
                close(pipes[2*j]);
                close(pipes[2*j+1]);
            }
            return 1;
        }
    }
    
    pid_t pids[n];
    
    // Fork all processes
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            // Clean up pipes and kill already forked processes
            for (int j = 0; j < 2*(n-1); j++) close(pipes[j]);
            for (int j = 0; j < i; j++) kill(pids[j], SIGKILL);
            return 1;
        }
        
        if (pids[i] == 0) {
            // Child process
            // Set up pipes
            if (i > 0) { // Not first command - redirect stdin from previous pipe
                if (dup2(pipes[2*(i-1)], STDIN_FILENO) < 0) {
                    perror("dup2 stdin");
                    exit(1);
                }
            }
            if (i < n-1) { // Not last command - redirect stdout to next pipe
                if (dup2(pipes[2*i+1], STDOUT_FILENO) < 0) {
                    perror("dup2 stdout");
                    exit(1);
                }
            }
            
            // Close all pipe file descriptors
            for (int j = 0; j < 2*(n-1); j++) {
                close(pipes[j]);
            }
            
            atomic_cmd_t *c = grp->commands[i];
            
            // Set up redirection (input redirection only for first command, 
            // output redirection only for last command)
            if (i == 0 && setup_input_redirection(c->input_file) < 0) {
                exit(1);
            }
            if (i == n-1 && setup_output_redirection(c->output_file, c->append_output) < 0) {
                exit(1);
            }
            
            execvp(c->name, c->args);
            printf("Command not found!\n");
            exit(127);
        }
    }
    
    // Parent: close all pipes
    for (int j = 0; j < 2*(n-1); j++) {
        close(pipes[j]);
    }
    
    // Wait for all processes in the background pipeline
    int result = 0;
    for (int i = 0; i < n; i++) {
        int status;
        if (waitpid(pids[i], &status, 0) < 0) {
            perror("waitpid");
            continue;
        }
        
        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            result = WEXITSTATUS(status);
        } else if (!WIFEXITED(status)) {
            result = 1;
        }
    }
    
    return result;
}

// Execute a pipeline of N commands
int execute_pipeline(cmd_group_t *grp) {
    int n = grp->cmd_count;
    if (n == 0) return 1;
    
    // Handle single command case
    if (n == 1) {
        return execute_single_command(grp->commands[0]);
    }
    
    int pipes[2*(n-1)];
    
    // Create all pipes
    for (int i = 0; i < n-1; i++) {
        if (pipe(pipes+2*i) < 0) {
            perror("pipe");
            // Clean up already created pipes
            for (int j = 0; j < i; j++) {
                close(pipes[2*j]);
                close(pipes[2*j+1]);
            }
            return 1;
        }
    }
    
    pid_t pids[n];
    pid_t pgid = 0; // Process group ID
    
    // Fork all processes
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            // Clean up pipes and kill already forked processes
            for (int j = 0; j < 2*(n-1); j++) close(pipes[j]);
            for (int j = 0; j < i; j++) kill(pids[j], SIGKILL);
            return 1;
        }
        
        if (pids[i] == 0) {
            // Child process
            // Set up process group
            if (i == 0) {
                setpgid(0, 0); // Create new process group
            } else {
                setpgid(0, pgid); // Join the process group
            }
            
            // Set up pipes
            if (i > 0) { // Not first command - redirect stdin from previous pipe
                if (dup2(pipes[2*(i-1)], STDIN_FILENO) < 0) {
                    perror("dup2 stdin");
                    exit(1);
                }
            }
            if (i < n-1) { // Not last command - redirect stdout to next pipe
                if (dup2(pipes[2*i+1], STDOUT_FILENO) < 0) {
                    perror("dup2 stdout");
                    exit(1);
                }
            }
            
            // Close all pipe file descriptors
            for (int j = 0; j < 2*(n-1); j++) {
                close(pipes[j]);
            }
            
            atomic_cmd_t *c = grp->commands[i];
            
            // Set up redirection (input redirection only for first command, 
            // output redirection only for last command)
            if (i == 0 && setup_input_redirection(c->input_file) < 0) {
                exit(1);
            }
            if (i == n-1 && setup_output_redirection(c->output_file, c->append_output) < 0) {
                exit(1);
            }
            
            execvp(c->name, c->args);
            printf("Command not found!\n");
            exit(127);
        }
        
        // Parent: set process group
        if (i == 0) {
            pgid = pids[i];
            setpgid(pids[i], pids[i]);
        } else {
            setpgid(pids[i], pgid);
        }
    }
    
    // Parent: close all pipes
    for (int j = 0; j < 2*(n-1); j++) {
        close(pipes[j]);
    }
    
    // Add pipeline processes to activities
    for (int i = 0; i < n; i++) {
        add_process(pids[i], grp->commands[i]->name, PROC_RUNNING);
    }
    
    // Set pipeline as foreground
    set_foreground_process(pgid, 0);
    
    // Wait for all processes in the pipeline
    int result = 0;
    for (int i = 0; i < n; i++) {
        int status;
        if (waitpid(pids[i], &status, WUNTRACED) < 0) {
            perror("waitpid");
            continue;
        }
        
        if (WIFSTOPPED(status)) {
            update_process_state(pids[i], PROC_STOPPED);
            // Add to job list if stopped
            char *cmd_str = malloc(256);
            snprintf(cmd_str, 256, "%s", grp->commands[i]->name);
            int job_id = add_job(pids[i], cmd_str, PROC_STOPPED);
            printf("[%d] Stopped %s\n", job_id, grp->commands[i]->name);
            free(cmd_str);
        } else {
            remove_process(pids[i]);
            if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
                result = WEXITSTATUS(status);
            } else if (!WIFEXITED(status)) {
                result = 1;
            }
        }
    }
    
    clear_foreground_process();
    return result;
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
// Launch a command group in background (Part D.2)
int execute_background(cmd_group_t *grp) {
    pid_t pid = fork();
    if (pid < 0) 
    {
        perror("fork failed at background fork");
        return 1;
    }
    
    if (pid == 0) 
    {
        // Child process: detach from terminal
        setsid(); // Create new session
        
        // Redirect stdin to /dev/null to prevent terminal access
        int null_fd = open("/dev/null", O_RDONLY);
        if (null_fd >= 0) {
            dup2(null_fd, STDIN_FILENO);
            close(null_fd);
        }
        
        // Set process group
        setpgid(0, 0);
        
        // Execute the command(s)
        int exit_code = 0;
        if (grp->cmd_count > 1) {
            // For background pipelines, we need special handling
            exit_code = execute_pipeline_background(grp);
        } else {
            atomic_cmd_t *cmd = grp->commands[0];
            
            // Handle redirection
            if (setup_input_redirection(cmd->input_file) < 0 ||
                setup_output_redirection(cmd->output_file, cmd->append_output) < 0) {
                exit(1);
            }
            
            if (is_builtin(cmd->name)) {
                exit_code = exec_builtin(cmd);
            } else {
                execvp(cmd->name, cmd->args);
                printf("Command not found!\n");
                exit(127);
            }
        }
        
        exit(exit_code);
    }
    
    // Parent: reconstruct command string and add to job list
    char *cmd_string = reconstruct_command_string(grp);
    
    // Add to background job list
    int job_id = add_job(pid, cmd_string, PROC_RUNNING);
    printf("[%d] %d\n", job_id, pid);
    
    // Add to activities list
    char *cmd_name = grp->commands[0]->name;
    add_process(pid, cmd_name, PROC_RUNNING);
    
    // Add to background job tracking (for completion notification)
    add_background_job(pid, cmd_string);
    
    free(cmd_string);
    return 0;
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------
int execute_sequential(shell_cmd_t *shell)              // Execute all cmd_groups sequentially
{
    
    cleanup_finished_jobs();                            // Clean up finished jobs before executing new commands
    cleanup_terminated_processes();
    
    int last_exit_code = 0;
    
    // Execute all command groups sequentially
    for (int i = 0; i < shell->group_count; i++)
    {
        cmd_group_t *grp = shell->groups[i];
        int exit_code = 0;
        
        if (grp->background) 
        {
            exit_code = execute_background(grp);
        }
        else if(grp->cmd_count > 1)
        {
            exit_code = execute_pipeline(grp);
        }
        else
        {
            exit_code = execute_single_command(grp->commands[0]);
        }
        
        // Continue executing subsequent commands even if current one fails
        if (exit_code != 0) {
            last_exit_code = exit_code;
        }
    }
    
    return last_exit_code;
}
