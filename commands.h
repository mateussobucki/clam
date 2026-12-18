#ifndef COMMANDS_H
#define COMMANDS_H

void hist_add(const char *line);
void hist_load(void);
void hist_save(void);
void hist_print(void);

void shell_cd(char **args);

#endif
