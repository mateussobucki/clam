CC = clang
READLINE := $(shell brew --prefix readline 2>/dev/null)
CFLAGS = -Wall -Wextra -g -fsanitize=address -fno-omit-frame-pointer -I$(READLINE)/include
LDFLAGS = -fsanitize=address -L$(READLINE)/lib -lreadline
SRCS = $(wildcard *.c)

shell: $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o clam $(LDFLAGS)

clean:
	rm -f clam
