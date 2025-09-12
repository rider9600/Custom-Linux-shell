#ifndef REDIRECTION_H
#define REDIRECTION_H

int setup_input_redirection(const char *file);
int setup_output_redirection(const char *file, int append);
int setup_multiple_input_redirections(char **files, int count);
int setup_multiple_output_redirections(char **files, int *append_modes, int count);

#endif
