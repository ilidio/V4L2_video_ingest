#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#include "common.h"

void error_exit(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

// A robust function to read a specific number of bytes from a socket.
// It handles partial reads and ensures all data is received.
ssize_t read_all(int sock, void *buf, size_t len) {
    size_t bytes_to_read = len;
    ssize_t bytes_read = 0;
    char *p = buf;

    while (bytes_to_read > 0) {
        bytes_read = read(sock, p, bytes_to_read);

        if (bytes_read <= 0) {
            // Error or client disconnected
            return bytes_read;
        }

        p += bytes_read;
        bytes_to_read -= bytes_read;
    }
    return len; // Return total bytes read on success
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    FrameReport report;

    // 1. Create server socket
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == -1) {
        error_exit("socket() failed");
    }

    // Allow reusing the address to avoid "Address already in use" errors
    int reuse = 1;
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        error_exit("setsockopt(SO_REUSEADDR) failed");
    }

    // 2. Bind socket to address and port
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        error_exit("bind() failed");
    }

    // 3. Listen for incoming connections
    if (listen(server_sock, 5) < 0) {
        error_exit("listen() failed");
    }

    printf("Server listening on port %d...\n", SERVER_PORT);

    // 4. Accept connections and handle data in a loop
    while (1) {
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_sock < 0) {
            perror("accept() failed");
            continue; // Continue to the next iteration to accept other connections
        }

        printf("Client connected: %s\n", inet_ntoa(client_addr.sin_addr));

        // Read the report from the client using the robust function
        ssize_t bytes_read = read_all(client_sock, &report, sizeof(report));

        if (bytes_read < 0) {
            perror("read() failed");
        } else if (bytes_read == 0) {
            printf("Client disconnected before sending full report.\n");
        } else if (bytes_read != sizeof(report)) {
            // This case should ideally not be reached with read_all, but we keep it for safety
            fprintf(stderr, "Received incomplete data: got %zd bytes, expected %zu\n", bytes_read, sizeof(report));
        } else {
            // Convert timestamp to human-readable format
            char time_buf[26];
            time_t raw_time = report.timestamp;
            struct tm *tm_info = localtime(&raw_time);
            strftime(time_buf, 26, "%Y-%m-%d %H:%M:%S", tm_info);

            printf("Received Report -> Timestamp: %s, Avg. Brightness: %u\n",
                   time_buf, report.average_brightness);
        }

        close(client_sock);
    }

    close(server_sock);
    return 0;
}
