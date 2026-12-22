# Compiler select and options
CC = gcc
CFLAGS = -DUNICODE -D_UNICODE -Wall -O2
LIBS = -lshlwapi -mconsole -municode
TARGET = fsearch.exe

# Every .c file
SRCS = src/main.c src/queue.c src/token.c src/wildcard.c src/search.c

# How to make the .exe from the .c files
$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) $(LIBS) -o $(TARGET)

# Cleanup
clean:
	del *.o $(TARGET) 2>nul

.PHONY: all clean