#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "commands.h"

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
    perror("cd");
    exit(EXIT_FAILURE);
  }

  if(getcwd(curr_dir, sizeof(curr_dir)) != NULL){
    setenv("OLDPWD", prev_dir, 1);
    setenv("CWD", curr_dir, 1);
  }
}
