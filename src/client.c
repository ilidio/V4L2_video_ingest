#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <sys/socket.h>
#include <arpa/inet.h>

// Use V4L2 headers only on Linux
#ifdef __linux__
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#endif

#include "common.h"

#define VIDEO_DEVICE "/dev/video0"
#define FRAME_WIDTH 640
#define FRAME_HEIGHT 480
#define BUFFER_COUNT 4

struct buffer {
    void *start;
    size_t length;
};

static void error_exit(const char *s) {
    fprintf(stderr, "%s: %s\n", s, strerror(errno));
    exit(EXIT_FAILURE);
}

#ifdef __linux__
// Simple processing: calculate average brightness of the frame
static uint8_t process_frame(const void *p, size_t size) {
    const uint8_t *data = p;
    unsigned long long sum = 0;
    if (size == 0) return 0;
    for (size_t i = 0; i < size; ++i) {
        sum += data[i];
    }
    return (uint8_t)(sum / size);
}
#endif

// Send the report to the server
static void send_report(const FrameReport *report) {
    int sock;
    struct sockaddr_in server_addr;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket() failed");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_ADDR);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect() failed");
        close(sock);
        return;
    }

    if (write(sock, report, sizeof(*report)) < 0) {
        perror("write() failed");
    }

    printf("Sent report: brightness = %u\n", report->average_brightness);
    close(sock);
}

#ifdef __linux__
// This is the main function for Linux, with V4L2 camera capture.
int main() {
    int fd;
    struct v4l2_format fmt;
    struct v4l2_requestbuffers req;
    struct v4l2_buffer buf;
    enum v4l2_buf_type type;
    struct buffer *buffers;

    // 1. Open V4L2 device
    fd = open(VIDEO_DEVICE, O_RDWR, 0);
    if (fd == -1) error_exit("open device");

    // 2. Set video format
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = FRAME_WIDTH;
    fmt.fmt.pix.height = FRAME_HEIGHT;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV; // A common format
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;
    if (ioctl(fd, VIDIOC_S_FMT, &fmt) == -1) error_exit("set format");

    // 3. Request buffers from the driver
    memset(&req, 0, sizeof(req));
    req.count = BUFFER_COUNT;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;
    if (ioctl(fd, VIDIOC_REQBUFS, &req) == -1) error_exit("request buffers");

    buffers = calloc(req.count, sizeof(*buffers));

    // 4. Map the buffers into application's address space
    for (unsigned int i = 0; i < req.count; ++i) {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        if (ioctl(fd, VIDIOC_QUERYBUF, &buf) == -1) error_exit("query buffer");

        buffers[i].length = buf.length;
        buffers[i].start = mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, buf.m.offset);
        if (buffers[i].start == MAP_FAILED) error_exit("mmap");
    }

    // 5. Queue the buffers to be filled by the driver
    for (unsigned int i = 0; i < req.count; ++i) {
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        if (ioctl(fd, VIDIOC_QBUF, &buf) == -1) error_exit("queue buffer");
    }

    // 6. Start video streaming
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_STREAMON, &type) == -1) error_exit("stream on");

    printf("Client started. Capturing frames from %s...\n", VIDEO_DEVICE);

    // 7. Main capture loop
    for (int i = 0; i < 20; ++i) { // Capture 20 frames for this example
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;

        // Dequeue a buffer (waits until a frame is ready)
        if (ioctl(fd, VIDIOC_DQBUF, &buf) == -1) error_exit("dequeue buffer");

        FrameReport report;
        report.timestamp = (uint32_t)time(NULL);
        report.average_brightness = process_frame(buffers[buf.index].start, buf.bytesused);

        send_report(&report);

        // Re-queue the buffer
        if (ioctl(fd, VIDIOC_QBUF, &buf) == -1) error_exit("re-queue buffer");
        
        sleep(1); // Capture one frame per second
    }

    // 8. Stop streaming and clean up
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd, VIDIOC_STREAMOFF, &type) == -1) error_exit("stream off");

    for (unsigned int i = 0; i < req.count; ++i) {
        munmap(buffers[i].start, buffers[i].length);
    }

    free(buffers);
    close(fd);
    printf("Client finished.\n");
    return 0;
}

#else

// This is the fallback main function for non-Linux systems (like macOS).
// It does not access any hardware. It sends simulated data.
int main() {
    printf("Client started in simulation mode (not on Linux).\n");
    printf("Sending 10 fake reports...\n");

    srand(time(NULL)); // Seed for random number generation

    for (int i = 0; i < 10; ++i) {
        FrameReport report;
        report.timestamp = (uint32_t)time(NULL);
        report.average_brightness = rand() % 256; // Fake brightness value

        send_report(&report);
        
        sleep(1); // Send one report per second
    }

    printf("Client finished.\n");
    return 0;
}

#endif
