CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -pthread
LDFLAGS = -pthread

TARGET = bakery
SOURCE = bakery.c

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

clean:
	rm -f $(TARGET)

test: $(TARGET)
	@echo "testing bakery simulation..."
	@echo "10 customer 1" | ./$(TARGET)
	@echo "11 customer 2" | ./$(TARGET)
	@echo "12 customer 3" | ./$(TARGET)
	@echo "<EOF>" | ./$(TARGET)

.PHONY: all clean test
