CC = clang
READLINE := $(shell brew --prefix readline 2>/dev/null)
INC = -I$(READLINE)/include
LIBS = -L$(READLINE)/lib -lreadline
SAN = -fsanitize=address,undefined -fno-omit-frame-pointer
SRCS = $(wildcard *.c)
HDRS = $(wildcard *.h)

clam: $(SRCS) $(HDRS)
	$(CC) -Wall -Wextra -g $(SAN) $(INC) $(SRCS) -o clam $(SAN) $(LIBS)

release: $(SRCS) $(HDRS)
	$(CC) -O2 -Wall -Wextra $(INC) $(SRCS) -o clam $(LIBS)

install: release
	sudo cp clam /usr/local/bin/

clean:
	rm -f clam

.PHONY: release install clean
