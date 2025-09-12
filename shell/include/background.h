#ifndef BACKGROUND_H
#define BACKGROUND_H

#include <sys/types.h>

void setup_background_handlers(void);
int add_background_job(pid_t pid, const char *command);
void reap_background_jobs(void);

#endif
