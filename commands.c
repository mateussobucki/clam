#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "commands.h"

#define HIST_MAX 1000
static char *hist[HIST_MAX];
static int hist_len = 0;

// history
static FILE *hist_open(const char *mode){
  char path[BUFSIZ];
  const char *home = getenv("HOME");
  if(!home) return NULL;
  snprintf(path, sizeof(path),"%s/.clam_history", home);
  return fopen(path, mode);
}

void hist_add(const char *line){
  size_t len = strcspn(line, "\n");
  if(strspn(line, "\t") == len) return;

  char *copy = strndup(line, len);
  if(!copy) return;

  if(hist_len > 0 && strcmp(hist[hist_len - 1], copy) == 0){
    free(copy);
    return;
  }
  if(hist_len == HIST_MAX){
    free(hist[0]);
    memmove(hist, hist + 1, sizeof(char *) * (HIST_MAX - 1));
    hist_len--;
  }
  add_history(copy);
  hist[hist_len++] = copy;
}

void hist_load(void){
  FILE *f = hist_open("r");
  if(!f) return;
  char *line = NULL;
  size_t cap = 0;
  while(getline(&line, &cap, f) != -1) hist_add(line);
  free(line);
  fclose(f);
}

void hist_save(void){
  FILE *f = hist_open("w");
  for(int i = 0; i < hist_len; i++){
    if(f) fprintf(f, "%s\n", hist[i]);
    free(hist[i]);
  }
  hist_len = 0;
  if(f) fclose(f);
}

void hist_print(void){
  for(int i = 0; i < hist_len; i++){
    printf("%5d  %s\n", i + 1, hist[i]);
  }
  fflush(stdout);
}

// cd
#define PATH_MAX 256
void shell_cd(char **args){
  char prev_dir[PATH_MAX];
  char curr_dir[PATH_MAX];
  const char *target_dir = args[1];

  if(getcwd(prev_dir, sizeof(prev_dir)) == NULL){
    perror("getcwd");
    exit(EXIT_FAILURE);
  }

  if(target_dir == NULL || strcmp(target_dir, "~") == 0){
    target_dir = getenv("HOME");
    if(target_dir == NULL){
      fprintf(stderr, "cd: HOME not set");
      exit(EXIT_FAILURE);
    }
  }

  else if(strcmp(target_dir, ".") == 0){
    target_dir = getenv("OLDPWD");
    if(target_dir == NULL){
      fprintf(stderr, "cd: OLDPWD not set");
      exit(EXIT_FAILURE);
    }
  }

  if(chdir(target_dir) != 0){
    fprintf(stderr, "cd: no such file or directory: %s\n", target_dir);
  }

  if(getcwd(curr_dir, sizeof(curr_dir)) != NULL){
    setenv("OLDPWD", prev_dir, 1);
    setenv("CWD", curr_dir, 1);
  }
}
