CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -g -O0
LDFLAGS = -pthread

SRCS = main.c ini.c config.c graph.c scheduler.c
OBJS = $(SRCS:.c=.o)
TARGET = scheduler

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean