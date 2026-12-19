#include "shell.h"
#include "commands.h"

/*
  Commands that are handled internly:
  cd
  history
  exit
*/

// TODO: implement heredoc

typedef enum{
  TOK_WORD,
  TOK_PIPE,
  TOK_RED_IN,
  TOK_RED_OUT,
  TOK_APPEND,
  TOK_HEREDOC,
  TOK_EOF
} TokenType;

typedef struct Token{
  TokenType type;
  char *val;
  struct Token *next;
}Token;

typedef struct Redir{
  TokenType type;
  char *target;
  char *body; //heredoc only
  struct Redir *next;
}Redir;

typedef struct Command{
  char **argv;
  int argc;
  Redir *redirs;
  struct Command *next;
}Command;

Token *new_token(char *val, TokenType type){
  Token *tok = malloc(sizeof(Token));

  tok->type = type;
  tok->val = val;
  tok->next = NULL;

  return tok;
}

static void free_tokens(Token *tok){
  while(tok){
    Token *next = tok->next;
    free(tok->val);
    free(tok);
    tok = next;
  }
}

int ismetachar(char c){
  return (c == '|' || c == '<' || c == '>');
}

static int is_redir(TokenType t){
  return t == TOK_RED_IN || t == TOK_RED_OUT ||
         t == TOK_HEREDOC|| t == TOK_APPEND;
}

char *read_line(void){
  char cwd[BUFSIZ];
  char prompt[BUFSIZ + 64];

  Getcwd(cwd, sizeof(cwd));
  snprintf(prompt, sizeof(prompt),
           "\001" BLUE "\002%s\001" RESET GREEN "\002 > \001" RESET "\002", cwd);

  return readline(prompt);
}

Token *tokenize(const char *input){
  Token head = {0};
  Token *curr = &head;
  size_t i = 0;

  while(input[i]){
    if(isspace(input[i])){
      i++;
      continue;
    }

    // |
    if(input[i] == '|'){
      curr->next = new_token(strdup("|"), TOK_PIPE);
      curr = curr->next;
      i++;
    }

    // > && >>
    else if(input[i] == '>'){
      if(input[i+1] == '>'){
        curr->next = new_token(strdup(">>"), TOK_APPEND);
        curr = curr->next;
        i+=2;
      }
      else{
        curr->next = new_token(strdup(">"), TOK_RED_OUT);
        curr = curr->next;
        i++;
      }
    }

    // < && <<
    else if(input[i] == '<'){
      if(input[i+1] == '<'){
        curr->next = new_token(strdup("<<"), TOK_HEREDOC);
        curr = curr->next;
        i+=2;
      }
      else{
        curr->next = new_token(strdup("<"), TOK_RED_IN);
        curr = curr->next;
        i++;
      }
    }
    else{
      char quote = 0;
      char *word = malloc(strlen(input + i) + 1);
      size_t len = 0;

      if(!word){
        perror("malloc");
        free_tokens(head.next);
        return NULL;
      }

      while(input[i]){
        char c = input[i];
        if(!quote && (isspace((unsigned char)c) || ismetachar(c))){
          break;
        }
        if(!quote && (c == '\'' || c == '"')){
          quote = c; //enter quote mode
        }
        else if(quote && c == quote){
          quote = 0; //exit quote mode
        }
        else{
          word[len++] = c;
        }
        i++;
      }
      word[len] = '\0';

      if(quote != 0){
        fprintf(stderr, "Syntax error: Unclosed quote\n");
        free(word);
        free_tokens(head.next);
        return NULL;
      }
      curr->next = new_token(word, TOK_WORD);
      curr = curr->next;
    }
  }
  curr->next = new_token(NULL, TOK_EOF);
  return head.next;
}

void add_arg(Command *cmd, char *arg){
  int count = 0;
  while(cmd->argv && cmd->argv[count]) count++;
  cmd->argv = realloc(cmd->argv, sizeof(char *) * (count + 2));
  cmd->argc = count + 1;
  cmd->argv[count] = strdup(arg);
  cmd->argv[count+1] = NULL;
}

void add_redir(Command *cmd, TokenType type, char *target){
  Redir *r = malloc(sizeof(Redir));
  r->type = type;
  r->target = strdup(target);
  r->next = NULL;

  if(!cmd->redirs){
    cmd->redirs = r;
  } else{
    Redir *tmp = cmd->redirs;
    while(tmp->next) tmp = tmp->next;
    tmp->next = r;
  }
}

static void free_redirs(Redir *r){
  while(r){
    Redir *next = r->next;
    free(r->target);
    free(r);
    r = next;
  }
}

void free_cmds(Command *cmd){
  while(cmd){
    Command *next = cmd->next;

    for(int i = 0; i < cmd->argc; i++)
      free(cmd->argv[i]);
    free(cmd->argv);

    free_redirs(cmd->redirs);
    free(cmd);
    cmd = next;
  }
}

Command *parse_pipeline(Token *tokens){
  if(!tokens || tokens->type == TOK_EOF) return NULL;
  if(tokens->type == TOK_PIPE){
    fprintf(stderr, "Syntax error: Unexpected '|'\n");
    return NULL;
  }

  Command *head = calloc(1, sizeof(Command));
  if(!head) return NULL;

  Command *curr_cmd = head;
  Token *tok = tokens;

  while(tok && tok->type != TOK_EOF){
    if(tok->type == TOK_WORD){
      add_arg(curr_cmd, tok->val);
      tok = tok->next;
    }
    else if(is_redir(tok->type)){
      Token *target = tok->next;
      if(!target || target->type != TOK_WORD){
        fprintf(stderr, "Syntax error: Expected word after redirection\n");
        goto fail;
      }
      add_redir(curr_cmd, tok->type, target->val);
      tok = target->next;
    }
    else if(tok->type == TOK_PIPE){
      Token *next = tok->next;
      if(!next || next->type == TOK_EOF){
        fprintf(stderr, "Syntax error: Expected command after '|'\n");
        goto fail;
      }
      curr_cmd->next = calloc(1, sizeof(Command));
      if(!curr_cmd->next) goto fail;
      curr_cmd = curr_cmd->next;
      tok = next;
    }
    else{
      fprintf(stderr, "Synxtax error: Unexpected token\n");
      goto fail;
    }
  }
  return head;
  fail:
    free_cmds(head);
    return NULL;
}

static char *read_heredoc(const char *delim){
  char *body = NULL;
  size_t size = 0;
  FILE *mem = open_memstream(&body, &size);
  if(!mem){ perror("open_memstream"); return NULL; }

  for(;;){
    char *line = readline(GREEN "> " RESET);
    if(!line){
      fprintf(stderr, "clam: heredoc ended by EOF, wanted %s", delim);
      break;
    }
    if(strcmp(line, delim) == 0) { free(line); break; }
    fputs(line, mem);
    fputc('\n', mem);
    free(line);
  }

  fclose(mem);
  return body;
}

static int read_heredocs(Command *cmd){
  for(; cmd; cmd = cmd->next){
    for(Redir *r = cmd->redirs; r; r = r->next){
      if(r->type == TOK_HEREDOC && !(r->body = read_heredoc(r->target))){
        return -1;
      }
    }
  }
  return 0;
}

static int apply_redirs(Redir *r){
  for(; r; r=r->next){
    int flags, dest = STDOUT_FILENO;

    if(r->type == TOK_HEREDOC){
      FILE *tmp = tmpfile();
      if(!tmp){ perror("tmpfile"); return -1;}
      fputs(r->body, tmp);
      rewind(tmp);
      if(dup2(fileno(tmp), STDIN_FILENO) < 0){ perror("dup2"); return -1; }
      fclose(tmp);
      continue;
    }

    if(r->type == TOK_RED_IN){
      flags = O_RDONLY;
      dest = STDIN_FILENO;
    }
    else if(r->type == TOK_RED_OUT){
      flags = O_WRONLY | O_CREAT | O_TRUNC;
    }
    else flags = O_WRONLY | O_CREAT | O_APPEND;

    int fd = open(r->target, flags, 0644);
    if(fd < 0){ perror(r->target); return -1; }
    if(fd != dest){
      if(dup2(fd, dest) < 0){ perror("dup2"); return -1; }
    }
    close(fd);
  }

  return 0;
}

void execute_pipeline(Command *cmd){
  int prev = -1, started = 0;

  for(; cmd; cmd = cmd->next){
    int fd[2] = {-1, -1};
    if(cmd->next && pipe(fd) < 0){ perror("pipe"); break; }

    pid_t pid = fork();
    if(pid < 0){
      perror("fork");
      if(cmd->next){ close(fd[0]); close(fd[1]); }
      break;
    }

    if(pid == 0){
      signal(SIGINT, SIG_DFL);
      if(prev != -1){ dup2(prev, STDIN_FILENO); close(prev); }
      if(cmd->next){
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);
      }
      if(apply_redirs(cmd->redirs) < 0) _exit(1);
      if(cmd->argc == 0) _exit(0);

      //builtin runs in child process
      if(strcmp(cmd->argv[0], "history") == 0){
        hist_print();
        _exit(0);
      }

      execvp(cmd->argv[0], cmd->argv);
      perror(RED "clam" RESET);
      _exit(127);
    }

    if(prev != -1) close(prev);
    if(cmd->next) close(fd[1]);
    prev = fd[0];
    started++;
  }

  if(prev != -1) close(prev);
  while(started-- > 0) wait(NULL);
}

void repl(){
  signal(SIGINT, SIG_IGN);
  hist_load();

  for(;;){
    char *line = read_line();
    if(!line) break;
    hist_add(line);

    Token *tokens = tokenize(line);
    Command *cmds = parse_pipeline(tokens);
    int should_exit = 0;

    if(cmds){
      char *name = cmds->argc > 0 ? cmds->argv[0] : NULL;
      int single = cmds->next == NULL;

      if(single && name && strcmp(name, "exit") == 0){
        should_exit = 1;
      }
      else if(single && name && strcmp(name, "cd") == 0){
        shell_cd(cmds->argv);
      }
      else if(single && name && strcmp(name, "history") == 0){
        hist_print();
      }
      else if(read_heredocs(cmds) == 0){
        execute_pipeline(cmds);
      }

    }

    free_cmds(cmds);
    free_tokens(tokens);
    free(line);

    if(should_exit) break;
  }

  hist_save();
}

int main(void){
  repl();
  return EXIT_SUCCESS;
}
