#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>

#define SERVER_PORT 8080
#define SERVER_ADDR "127.0.0.1"

// The data structure sent from the client to the server.
// Using __attribute__((packed)) to ensure the struct is sent over the network
// without any padding bytes, making it have a consistent size.
typedef struct __attribute__((packed)) {
    uint32_t timestamp;      // UNIX timestamp
    uint8_t average_brightness; // A simple metric (0-255)
} FrameReport;

#endif // COMMON_H
