# clam

A small Unix shell written in C. It reads a line, tokenizes it, parses it into a pipeline of commands, and runs them with `fork`/`execvp`, with support for pipes, file redirections, quoting, and a couple of built-ins.

```
~/Users/you/projects/clam > ls -la | grep .c > sources.txt
~/Users/you/projects/clam > cat < sources.txt
```

## Features

- **External commands**: anything on your `PATH`, run through `execvp`
- **Pipelines**: chain any number of commands with `|`
- **Redirections**:
  - `<  file` reads stdin from a file
  - `>  file` writes stdout to a file (truncates it)
  - `>> file` appends stdout to a file
  - `<< file` reads stdin from inline input until a line matching EOF is reached
- **Quoting**: single (`'...'`) and double (`"..."`) quotes group words that contain spaces or metacharacters, e.g. `echo "a | b"`
- **Built-ins**: `cd`, `exit` and `history`
- **Prompt**: shows the current working directory in color
- **Signals**: `Ctrl-C` interrupts the running command, not the shell
- **Syntax errors**: reports unclosed quotes, a leading or trailing `|`, and a redirection with no target

## Building

You need `clang` and `make`.

```sh
make clam     # build ./clam with debug symbols and AddressSanitizer
make install  # builds clam available for the whole computer
make clean    # removes the binary
```

The default build uses debug symbols and AddressSanitizer (`-g -fsanitize=address`) to catch memory errors while you develop. For a plain build, remove the `$(SAN)` variable from the compile command in `Makefile`.

## Usage

```sh
./clam || clam if you ran make install
```

Type commands at the prompt. Exit with `exit` or `Ctrl-D`.

### Built-ins

| Command    | Behavior                                                      |
|------------|---------------------------------------------------------------|
| `cd`       | Go to `$HOME`                                                 |
| `cd ~`     | Go to `$HOME`                                                 |
| `cd <dir>` | Go to `<dir>`; updates `OLDPWD`                               |
| `cd .`     | Go back to the previous directory (`$OLDPWD`)                 |
| `history`  | Display commands history                                      |
| `exit`     | Quit the shell                                                |

Built-ins run only when they are the sole command on the line. Inside a pipeline they are passed to `execvp` like any other command.

## How it works

Each line goes through three stages:

1. **Tokenize** (`tokenize`): splits the input into a linked list of tokens: words, `|`, `<`, `>`, `>>`, `<<`. Quotes are stripped here, and quoted text stays in one word.
2. **Parse** (`parse_pipeline`): turns the tokens into a linked list of `Command`s. Each holds an `argv` array and a list of redirections. A `|` starts a new command.
3. **Execute** (`execute_pipeline`): for each command, creates a pipe if another command follows, forks, connects the child's stdin and stdout to the neighboring pipes, applies the file redirections, and calls `execvp`. The parent closes its copies of the pipe ends and waits for every child.

## Project layout

```
.
├── Makefile
├── shell.h      # shared includes, color macros, helper prototypes
├── shell.c      # REPL, tokenizer, parser, pipeline execution
├── commands.h
├── commands.c   # built-in commands (cd, history)
└── utils.c      # small helpers (Getcwd wrapper)
```

## Limitations

- No environment variable expansion (`$VAR`), globbing (`*.c`), or `~` expansion in arguments.
- No `;`, `&&`, `||`, background jobs (`&`), or subshells.
- `cd .` goes to the previous directory, unlike bash, where `cd -` does that and `.` means the current directory.
