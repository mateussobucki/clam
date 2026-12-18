#ifndef HIST_H
#define HIST_H

#include "shell.h"

void hist_add(const char *line);
void hist_load(void);
void hist_save(void);
void hist_print(void);

#endif
