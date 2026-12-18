#include "hist.h"

#define HIST_MAX 1000
static char *hist[HIST_MAX];
static int hist_len = 0;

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
  hist[hist_len++] = copy;
  add_history(copy);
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
