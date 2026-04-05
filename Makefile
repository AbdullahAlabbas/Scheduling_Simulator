CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -Iinclude
TARGET  = scheduler
BUILD   = build

SRCS    = main.c \
          src/core/globals.c \
          src/core/simulation.c \
          src/input/input.c \
          src/schedulers/fcfs.c \
          src/schedulers/sjf.c \
          src/schedulers/round_robin.c \
          src/schedulers/priority.c \
          src/metrics/metrics.c \
          src/output/output.c

OBJS    = $(addprefix $(BUILD)/, $(notdir $(SRCS:.c=.o)))

vpath %.c . src/core src/input src/schedulers src/metrics src/output

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD) $(TARGET)

run: $(TARGET)
	./$(TARGET) workload.txt
