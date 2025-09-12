#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>
#include<sys/types.h>
#include "../include/ping_cmd.h"
static int is_valid_number(const char *s)
{
    if (!s || !*s)
        return 0;
    char *end;
    strtol(s, &end, 10);
    return *end == '\0';
}
//------------------------------------------------------llmcode starts here------------------------------------------------------------------------------------------

int handle_ping(char **args, int argc)
{
    if (argc != 3 || !is_valid_number(args[1]) || !is_valid_number(args[2]))
    {
        printf("Invalid syntax!\n");
        return 0;
    }
    pid_t pid = atoi(args[1]);
    int sig = atoi(args[2]) % 32;
    if (kill(pid, sig) == -1)
    {
        if (errno == ESRCH)
            printf("No such process found\n");
        else
            perror("kill");
        return 0;
    }
    printf("Sent signal %d to process with pid %d\n", atoi(args[2]), pid);
    return 1;
}

//------------------------------------------------------llmcode ends here------------------------------------------------------------------------------------------