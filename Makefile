
CC = clang
CFLAGS = -std=c11 -O3 -Wall -Wextra -Wpedantic

TARGET = raffle_audit
SOURCE = raffle_audit.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
