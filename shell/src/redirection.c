
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include "../include/redirection.h"

int setup_input_redirection(const char *file) {
    if (!file) return 0;
    
    int fd = open(file, O_RDONLY);
    if (fd < 0) { 
        printf("No such file or directory\n"); 
        return -1; 
    }
    
    if (dup2(fd, STDIN_FILENO) < 0) { 
        perror("dup2"); 
        close(fd); 
        return -1; 
    }
    
    close(fd);
    return 0;
}

int setup_output_redirection(const char *file, int append) {
    if (!file) return 0;
    
    int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    int fd = open(file, flags, 0644);
    if (fd < 0) { 
        printf("Unable to create file for writing\n"); 
        return -1; 
    }
    
    if (dup2(fd, STDOUT_FILENO) < 0) { 
        perror("dup2"); 
        close(fd); 
        return -1; 
    }
    
    close(fd);
    return 0;
}

// Handle multiple input redirections - process in order, fail on first error
int setup_multiple_input_redirections(char **files, int count) {
    if (!files || count == 0) return 0;
    
    // Try each redirection in order until one succeeds or all fail
    for (int i = 0; i < count; i++) {
        int fd = open(files[i], O_RDONLY);
        if (fd < 0) {
            printf("No such file or directory\n");
            return -1; // Fail on first error
        }
        
        // If not the last redirection, close this fd and try the next
        if (i < count - 1) {
            close(fd);
            continue;
        }
        
        // Last redirection - set it up
        if (dup2(fd, STDIN_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }
    return 0;
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------
// Handle multiple output redirections - process in order, fail on first error
int setup_multiple_output_redirections(char **files, int *append_modes, int count) {
    if (!files || count == 0) return 0;
    
    // Try each redirection in order until one succeeds or all fail
    for (int i = 0; i < count; i++) {
        int flags = O_WRONLY | O_CREAT | (append_modes[i] ? O_APPEND : O_TRUNC);
        int fd = open(files[i], flags, 0644);
        if (fd < 0) {
            printf("Unable to create file for writing\n");
            return -1; // Fail on first error
        }
        
        // If not the last redirection, close this fd and try the next
        if (i < count - 1) {
            close(fd);
            continue;
        }
        
        // Last redirection - set it up
        if (dup2(fd, STDOUT_FILENO) < 0) {
            perror("dup2");
            close(fd);
            return -1;
        }
        close(fd);
    }
    return 0;
}
//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------