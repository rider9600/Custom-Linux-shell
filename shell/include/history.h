#ifndef HISTORY_H
#define HISTORY_H

// Function declarations for history management
void init_history(void);
void add_to_history(const char *command);
void print_history(void);
void clear_history(void);
char *get_history_command(int index);
int is_log_command(const char *command);
void save_history_on_exit(void);

#endif
