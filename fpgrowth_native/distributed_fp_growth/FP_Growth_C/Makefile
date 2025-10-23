CC = gcc
CFLAGS = -std=c11 -Wall -g

# Source files
SRCS = main_c.c fpgrowth_c.c db_c.c
# Object files
OBJS = $(SRCS:.c=.o)

# Output executable
TARGET = fpgrowth_c

# Default target
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Compile .c to .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build files
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
