CC = gcc
CFLAGS = -Wall -Wextra -Werror -fanalyzer -O3
SRC = file-search.c
TARGET = file-search


.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean: 
	rm -f $(TARGET)