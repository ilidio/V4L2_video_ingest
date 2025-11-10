CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -I./src

TARGET_SERVER = server
TARGET_CLIENT = client

SRC_SERVER = src/server.c
SRC_CLIENT = src/client.c

# Add platform-specific flags
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
	LDFLAGS_CLIENT = -lv4l2
endif

all: $(TARGET_SERVER) $(TARGET_CLIENT)

$(TARGET_SERVER): $(SRC_SERVER) src/common.h
	$(CC) $(CFLAGS) -o $(TARGET_SERVER) $(SRC_SERVER)

$(TARGET_CLIENT): $(SRC_CLIENT) src/common.h
	$(CC) $(CFLAGS) -o $(TARGET_CLIENT) $(SRC_CLIENT) $(LDFLAGS_CLIENT)

clean:
	rm -f $(TARGET_SERVER) $(TARGET_CLIENT)

.PHONY: all clean
