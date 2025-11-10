# V4L2 Camera Ingest and TCP Communication Simulator

This project is a simple hardware-in-the-loop (HIL) simulation in C. It demonstrates capturing frames from a webcam on Linux, performing minimal processing, and sending the results to a server over a simple TCP socket.

This project is designed to showcase skills in:
- Low-level C programming
- Linux system calls and APIs (V4L2 for video)
- Network programming (TCP sockets)
- Basic simulation of an industrial edge device

## Architecture

The project consists of two main components:

1.  **`client` (Camera Ingestor):**
    - Connects to a V4L2 device (e.g., `/dev/video0`) on Linux.
    - Captures video frames.
    - Performs a "defect detection" by calculating the average brightness of the frame.
    - Sends a report containing a timestamp and the brightness value to the `server`.
    - On non-Linux systems (like macOS), it runs in a simulation mode, sending random brightness values.

2.  **`server` (Controller Simulator):**
    - Listens for TCP connections on port 8080.
    - Receives reports from the `client`.
    - Prints the received data to the console.

## How to Build and Run

### Prerequisites

-   `gcc` and `make`.

**For Linux (with V4L2 camera support):**
-   A Linux environment (like Ubuntu, Debian, Fedora).
-   A webcam connected to your machine.
-   `libv4l-dev`:
    -   On Debian/Ubuntu: `sudo apt-get install libv4l-dev`
    -   On Fedora: `sudo dnf install libv4l-devel`

### Build

To compile both the client and server, run:
```bash
make
```

### Run on Linux (with V4L2 Camera)

1.  **Start the server:**
    Open a terminal and run:
    ```bash
    ./server
    ```
    The server will start and wait for a client to connect.

2.  **Run the client:**
    Open a second terminal and run:
    ```bash
    ./client
    ```
    The client will start capturing frames from your webcam, processing them, and sending data to the server. You will see the output from the server in its terminal window.

### Run on macOS (Simulation Mode)

On macOS, the client will run in a simulation mode, sending random data instead of capturing from a camera. The server will function identically.

1.  **Start the server:**
    Open a terminal and run:
    ```bash
    ./server
    ```
    The server will start and wait for a client to connect.

2.  **Run the client:**
    Open a second terminal and run:
    ```bash
    ./client
    ```
    The client will indicate it's running in simulation mode and send random brightness values to the server. You will see the simulated reports in the server's terminal.

### Clean Up

To remove the compiled executables:
```bash
make clean
```