# Multi-Process UDP Network Messaging System (Assignment Submission)

## 1. Objective & Approach

For this task, I analyzed and configured a multi-process peer-to-peer messaging system written in C over UDP. Rather than handling user input and network sockets inside a single blocking loop, the system splits each node into **five concurrent processes** (`uis`, `uir`, `brain`, `mouth`, `ear`) that communicate locally via binary queue files and externally over UDP sockets.

### Key Architectural Concepts
* **Process Separation (`fork` & `execl`):** Separating user input, message routing, terminal display, and UDP send/receive into independent processes prevents `scanf()` from blocking incoming network packets.
* **File-Based IPC Queues:** Processes within a node exchange data through binary files (`ub`, `bm`, `eb`, `bu`) inside a dedicated system directory, polling with `nanosleep()` to avoid high CPU usage.
* **Binary Record Format:** Messages in both the local queue files and UDP datagrams use a structured layout: `[4-byte port][4-byte length][message payload]`.
* **Multi-Node Isolation:** Because each instance uses its own directory for IPC queues and binds to a user-specified UDP port, multiple nodes can run simultaneously in separate terminals and communicate with each other.

---

## 2. System Architecture & Files

When `./uis` starts, it spawns `brain` and `uir`, and `brain` subsequently spawns `mouth` and `ear`.

### Source Files & Binaries
* **`uis.c` (`uis`):** Entry point. Validates command-line arguments, creates the system directory, initializes the queue files, launches `brain` and `uir`, and reads destination ports and messages from the user to write into `ub`.
* **`brain.c` (`brain`):** Central message coordinator. Launches `mouth` and `ear`, and relays records from `ub` $\rightarrow$ `bm` (outgoing) and `eb` $\rightarrow$ `bu` (incoming).
* **`mouth.c` (`mouth`):** Reads outgoing records from `bm` and transmits them via UDP (`sendto`) to the target port on `127.0.0.1`.
* **`ear.c` (`ear`):** Binds a UDP socket to `<listen-port>`, receives incoming packets (`recvfrom`), extracts the sender's port, and writes the record into `eb`.
* **`uir.c` (`uir`):** Monitors `bu` for incoming messages and prints them to the user's terminal.
* **`concat.c` / `concat.h`:** Utility function used to concatenate the system directory path with the queue filenames.

### Local IPC Queue Files (`<system-directory>/`)
* **`ub`** (`uis` $\rightarrow$ `brain`): Outgoing messages entered by the user.
* **`bm`** (`brain` $\rightarrow$ `mouth`): Outgoing messages queued for UDP transmission.
* **`eb`** (`ear` $\rightarrow$ `brain`): Incoming UDP packets captured from remote nodes.
* **`bu`** (`brain` $\rightarrow$ `uir`): Incoming messages queued for terminal display.

---

## 3. Inter-Node Communication Flow

When **Node A** (`sys_a`, port `8080`) sends a message to **Node B** (`sys_b`, port `9090`):

1. **User Input:** On Node A, the user enters destination port `9090` and a message. `uis` writes `[9090][length][message]` to `sys_a/ub`.
2. **Outgoing Routing:** Node A's `brain` reads from `sys_a/ub` and writes the record to `sys_a/bm`.
3. **UDP Transmission:** Node A's `mouth` reads `sys_a/bm` and sends the payload as a UDP packet to `127.0.0.1:9090`.
4. **UDP Reception:** Node B's `ear` (bound to port `9090`) receives the datagram via `recvfrom()`, identifies the sender's source port (`8080`), and writes `[8080][length][message]` to `sys_b/eb`.
5. **Incoming Routing:** Node B's `brain` reads `sys_b/eb` and forwards the record to `sys_b/bu`.
6. **Display:** Node B's `uir` reads `sys_b/bu` and prints:
   ```text
   From port 8080: <message>
   ```

---

## 4. Build, Run & Clean Instructions (`Makefile`)

I created a `Makefile` to automate compiling, running, and cleaning the binaries and temporary directories:

* **Compile all executables:**
  ```bash
  make
  ```
* **Build and run a default instance (`sys_a` on port `8080`):**
  ```bash
  make run
  ```
* **Remove compiled executables and temporary queue directories:**
  ```bash
  make clean
  ```

---

## 5. Multi-Node Usage & Sample Test Cases

To run multiple nodes, open a separate terminal for each instance with a unique directory name and listen port (`1`–`65535`):

```bash
./uis <system-directory> <listen-port>
```

### Sample Run (3 Nodes Communicating)

#### **Terminal 1 (Node A — Port 8080)**
```bash
./uis sys_a 8080
```
```text
Destination port or (0 to quit): 9090
Message: Hello Node B
Destination port or (0 to quit): 7070
Message: Hello Node C
From port 9090: Received your message, Node A!
Destination port or (0 to quit): 0
```

#### **Terminal 2 (Node B — Port 9090)**
```bash
./uis sys_b 9090
```
```text
From port 8080: Hello Node B
Destination port or (0 to quit): 8080
Message: Received your message, Node A!
Destination port or (0 to quit): 0
```

#### **Terminal 3 (Node C — Port 7070)**
```bash
./uis sys_c 7070
```
```text
From port 8080: Hello Node C
Destination port or (0 to quit): 0
```

### Termination
Entering `0` at the destination port prompt causes `uis` to close file streams, send `SIGTERM` to its child processes, reap them via `waitpid()`, and exit cleanly.
