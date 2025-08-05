# Raw TCP Handshake Client

This project demonstrates a custom implementation of a TCP 3-way handshake using raw sockets in C++. It manually constructs IP and TCP headers and sends packets using `sendto()`, effectively simulating how TCP connections are established at a low level without using the standard socket API (`connect()` etc).

## Features

- Sends a manually crafted TCP SYN packet to a server.
- Waits for a SYN-ACK response.
- Sends a manually crafted ACK packet to complete the TCP handshake.
- Parses and prints TCP flags from incoming packets.
- Implements custom checksum logic for IP and TCP headers.

## Build Instructions

### Prerequisites

- **Linux** OS (required for raw sockets)
- **g++** compiler
- **Root privileges** to run raw socket programs

### Using Makefile

To compile the program using the provided `Makefile`, simply run:

```
make
```

This will compile client.cpp and server.cpp and produce an executable named client and server respectively.

To clean up the build files, run:
```
make clean
```

### Usage
After compiling the files, run
```
sudo ./server
``` 
in one terminal and 
```
sudo ./client
```
in another terminal.

By default, it connects to 127.0.0.1 on port 12345, sending packets from source port 54321.

You must run the program with sudo due to raw socket usage.

## Code Overview

### Server side

The `server.cpp` simulates the **server side** of a manual TCP 3-way handshake using **raw sockets**. It listens for a TCP SYN packet, replies with a SYN-ACK, and completes the handshake upon receiving a final ACK — all done manually, bypassing the OS's built-in TCP stack.

#### Key Components
| Part                     | Description |
|--------------------------|-------------|
| **Raw Socket Setup**     | Creates a raw socket using `socket(AF_INET, SOCK_RAW, IPPROTO_TCP)` and sets `IP_HDRINCL` to manually craft IP headers. |
| **Packet Reception**     | Uses `recvfrom()` to read incoming IP packets and extracts TCP headers for inspection. |
| **SYN Detection**        | Filters packets with SYN set, ACK unset, destined to `SERVER_PORT`, and with expected sequence number (`seq == 200`). |
| **SYN-ACK Construction** | Manually constructs the SYN-ACK response by filling both IP and TCP headers. Sets flags (`syn = 1`, `ack = 1`) and correct sequence numbers. |
| **Sending SYN-ACK**      | Uses `sendto()` to send the crafted SYN-ACK packet. Sets `check = 0` for checksum auto-computation by the kernel. |
| **ACK Validation**       | Awaits final ACK (`ack = 1`, `syn = 0`, `seq == 600`) to complete the 3-way handshake. |
| **Debug Output**         | Uses `print_tcp_flags()` to display flag and sequence info for each packet received for clarity. |

#### Handshake Sequence

The server handles the following sequence:

1. **SYN** ← Waits for a TCP SYN from client with `seq = 200`.
2. **SYN-ACK** → Sends a SYN-ACK with `seq = 400`, `ack_seq = 201`.
3. **ACK** ← Expects a final ACK from client with `seq = 600`.

#### Notes

- **Root Privileges Required**: Raw sockets need superuser access.
- **Continuous Loop**: Runs until handshake is complete, filtering only relevant packets.

### Client side

The `client.cpp` demonstrates a manual TCP 3-way handshake using raw sockets in C++. It constructs and sends raw TCP/IP packets without relying on standard socket abstractions. Here's a breakdown of the core components:

#### Key Components

| Part | Description |
|------|-------------|
| **Checksum Calculation** | Implements the standard Internet checksum algorithm for both IP and TCP headers. Also constructs a TCP pseudo-header for accurate checksum computation. |
| **Raw Socket Setup** | Uses `socket(AF_INET, SOCK_RAW, IPPROTO_TCP)` and enables `IP_HDRINCL` to manually create IP headers. |
| **Packet Construction** | Manually fills in fields of `iphdr` and `tcphdr` structs for each step in the handshake (SYN, SYN-ACK, ACK). |
| **SYN Packet** | Sends a crafted TCP SYN packet to the server with sequence number and relevant flags set. |
| **Listening for SYN-ACK** | Listens for incoming packets and filters for valid SYN-ACK responses using TCP header inspection. |
| **Sending ACK** | Constructs and sends an ACK packet in response to a valid SYN-ACK to complete the handshake. |
| **Timeout Handling** | Uses `SO_RCVTIMEO` to avoid blocking indefinitely while waiting for a SYN-ACK. |
| **Debug Info** | Prints TCP flags and sequence numbers for each received packet for debugging and verification. |

#### Handshake Sequence

The client performs the following:

1. **SYN** → Send a TCP SYN to initiate connection.
2. **SYN-ACK** ← Wait for a SYN-ACK from the server.
3. **ACK** → Send an ACK to complete the handshake.

This gives a low-level view into the TCP connection initiation process by manually simulating what the kernel does under-the-hood.

## Collaborators
- Nimmala Rithika Redddy - 220716
- Sanapala Jaswanth - 220955