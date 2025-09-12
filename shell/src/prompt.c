#include <unistd.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pwd.h>
#include "../include/prompt.h"

static char home_dir[PATH_MAX];
static char prev_dir[PATH_MAX];

void init_shell_dirs(void)
{
    // Set shell's home directory to current working directory at startup
    // This directory will be displayed as ~ in the prompt
    if (getcwd(home_dir, sizeof(home_dir)) == NULL) {
        perror("getcwd");
        exit(1);
    }
    
    prev_dir[0] = '\0';
}

int update_cwd(const char *new_dir)
{
    char temp[PATH_MAX];
    if (getcwd(temp, sizeof(temp)) == NULL)
        return 0;
    if (chdir(new_dir) != 0)
        return 0;
    strncpy(prev_dir, temp, sizeof(prev_dir));
    return 1;
}

const char *get_home_dir(void) { return home_dir; }

const char *get_current_dir(void) 
{
    static char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        return "."; // fallback
    }
    return cwd;
}

const char *get_prev_dir(void) { return prev_dir; }

// Change directory without updating prev_dir
int change_dir_only(const char *new_dir)
{
    if (chdir(new_dir) != 0)
        return 0;
    return 1;
}

// Set the prev_dir manually
void set_prev_dir(const char *dir)
{
    strncpy(prev_dir, dir, sizeof(prev_dir));
    prev_dir[sizeof(prev_dir) - 1] = '\0';
}

void display_prompt(void)
{
    char display[PATH_MAX];
    const char *current = get_current_dir(); // Get actual current directory
    
    // Check if current directory is home or a subdirectory of home
    size_t home_len = strlen(home_dir);
    if (strncmp(current, home_dir, home_len) == 0) {
        if (current[home_len] == '\0') {
            // Exactly home directory
            strcpy(display, "~");
        } else if (current[home_len] == '/') {
            // Subdirectory of home
            snprintf(display, sizeof(display), "~%s", current + home_len);
        } else {
            // Home dir is prefix but not ancestor (e.g., /home/user vs /home/username)
            strcpy(display, current);
        }
    } else {
        // Not under home directory
        strcpy(display, current);
    }
    
    struct passwd *pw = getpwuid(geteuid());
    char *user = pw ? pw->pw_name : "user";
    char host[256];
    gethostname(host, sizeof(host));
    printf("<%s@%s:%s> ", user, host, display);
    fflush(stdout);
}
