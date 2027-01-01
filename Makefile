# Use gcc
CC = cc
# Following flags to use while compiling
CFLAGS = -Wall -Wextra -std=c17

# This is the directory where everything goes
BUILD = build

# Name of our executable and location
all: $(BUILD)/app

# We need all object files to create app
$(BUILD)/app: $(BUILD)/test.o $(BUILD)/alloc.o  
	$(CC) $(BUILD)/test.o $(BUILD)/alloc.o -o $(BUILD)/app

# Take the .c file and compile it to an object file
$(BUILD)/test.o: test.c | $(BUILD)
	$(CC) $(CFLAGS) -c test.c -o $(BUILD)/test.o

$(BUILD)/alloc.o: alloc.c | $(BUILD)
	$(CC) $(CFLAGS) -c alloc.c -o $(BUILD)/alloc.o

# What will make do to create build directory 
$(BUILD):
	mkdir -p $(BUILD)

# Command to run the app
run: $(BUILD)/app
	$(BUILD)/app

clean: 
	rm -rf $(BUILD)

# Sub commands available to use with make (like make run)
.PHONY: all run clean
