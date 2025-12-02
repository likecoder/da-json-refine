# Makefile for JSON Formatter
CC = g++
CFLAGS = -Wall -Wextra -std=c++17 -O2
TARGET = json-formatter
SRC = json-formatter.cpp
OBJ = $(SRC:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJ)

.PHONY: all clean