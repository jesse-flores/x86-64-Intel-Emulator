CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pedantic -g -w
# yep... hiding the warnings... shhhhh...

SRCS = main.c cpu.c memory.c decode.c flags.c
OBJS = $(SRCS:.c=.o)
EXEC = emulator

all: $(EXEC)

$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(EXEC)