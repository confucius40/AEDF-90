CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -O2
TARGET := aedf90
SOURCE := aedf.c

.PHONY: all build clean install

all: build

build: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(SOURCE) -o $(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET) /usr/local/bin/$(TARGET)

clean:
	rm -f $(TARGET)
	rm -f .aedf90-build.c
	rm -f .aedf90-*.c
