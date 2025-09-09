#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "prompt.h"
#include "parser.h"
#include "builtin.h"
#include "history.h"
int main() {
    init_shell_dirs();                                        //see prompt.c
    init_history();                                           // see history.c  
    char line[1024];
    while(1)
    {
        display_prompt();
        if(fgets(line, sizeof(line),stdin)==NULL) 
        {
            printf("logout\n");
            break;                                           
        }
        line[strcspn(line, "\n")] = '\0';                     // Remove newline
        if (strlen(line)==0)                                  // Skip empty lines
        {
            continue;
        }
        if(!parse_shell_cmd(line))                            //Parse command according to grammar
        {
            printf("Invalid Syntax!\n");
            continue;
        }
        if (!is_log_command(line))                            //for not to store the log command 
        {
            add_to_history(line);
        }
        
         // Label for re-processing after log execute
        // Extract command and arguments
        char *args[100];
        int arg_count;
        extract_command_tokens(line, args, &arg_count);
        if (arg_count > 0) {
            if (is_builtin_command(args[0])) {
                // Handle builtin commands
                if (strcmp(args[0], "hop") == 0) {
                    handle_hop(args, arg_count);
                } else if (strcmp(args[0], "reveal") == 0) {
                    handle_reveal(args, arg_count);
                } else if (strcmp(args[0], "log") == 0) {
                    handle_log(args, arg_count, line);
                }
            } else {
                // For now, just indicate that external commands aren't implemented
                printf("Command not found!\n");
            }
        }
        
        // Free allocated memory
        free_command_tokens(args, arg_count);
    }
    
    return 0;
}
