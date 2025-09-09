#include "prompt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>

static char home_dir[PATH_MAX]; // shell home dir
static char cwd[PATH_MAX]; // current working dir
static char prev_dir[PATH_MAX]; // previous working dir
//initializes the home directory and current working directory and makes the prev dir =NULL
void init_shell_dirs() 
{
    if (getcwd(home_dir, sizeof(home_dir))==NULL)
    {
        printf("error finding the  homedir");
        exit(1);
    }
    strncpy(cwd, home_dir, sizeof(cwd));
    prev_dir[0] = '\0';
}
// Display prompt
void display_prompt()//using single if condition categorising the ~ and ~/inside directories
{
    char username[256],hostname[256],display_path[PATH_MAX];
    getlogin_r(username, sizeof(username));//retrieving username
    gethostname(hostname, sizeof(hostname));//retrieving hostname    
    if (strncmp(cwd, home_dir, strlen(home_dir))==0) 
    {
        snprintf(display_path, sizeof(display_path), "~%s", cwd + strlen(home_dir));
    } 
    else 
    {
        strncpy(display_path, cwd, sizeof(display_path));
    }
    printf("<%s@%s:%s> ", username, hostname, display_path);
    fflush(stdout);//for responsive 
}

// Update cwd and store previous dir, return 1 if success
int update_cwd(const char *new_dir) {
    char temp[PATH_MAX];
    if (getcwd(temp, sizeof(temp)) == NULL) return 0;
    
    // Save current as previous
    strncpy(prev_dir, temp, sizeof(prev_dir));
    if (chdir(new_dir) != 0) return 0;
    if (getcwd(cwd, sizeof(cwd)) == NULL) return 0;
    return 1;
}

// Getters for other modules
const char* get_home_dir(void) { return home_dir; }
const char* get_current_dir(void) { return cwd; }
const char* get_prev_dir(void) { return prev_dir; }
