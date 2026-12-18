CC = clang
CFLAGS = -Wall -Wextra -g -fsanitize=address -fno-omit-frame-pointer
LDFLAGS = -fsanitize=address -ledit
SRCS = $(wildcard *.c)

shell: $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o clam $(LDFLAGS)

clean:
	rm -f clam
