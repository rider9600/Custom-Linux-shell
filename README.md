# Custom POSIX Shell

This directory contains a modular, POSIX-compliant shell implemented in C, designed to meet advanced shell functionality requirements as specified in the assignment. The codebase is organized to ensure clarity, maintainability, and strict adherence to POSIX standards.

---

## Features Overview

### 🖥️ Prompt & Input
- **Custom Prompt:** Displays `<Username@SystemName:current_path>`, showing `~` for the home directory.
- **Input Handling:** Supports reading user input with multi-line command support and re-displays prompt after every command.

### 🧮 Parsing & Validation
- **Grammar-Based Parsing:** Implements a context-free grammar parser split between `parser.c` and `new_parser.c`.
- **Syntax Checking:** Detects invalid commands and prints `Invalid Syntax!` as required.

### 🏠 Built-in Commands
- **hop:** Change directory (`hop ~`, `.`, `..`, `-`, or any path), includes previous directory tracking and error handling.
- **reveal:** List directory contents with options `-a` (all files), `-l` (line format), or both, with lexicographic sorting.
- **log:** Maintains a persistent command history of 15 entries without duplicates and excludes logging `log` commands themselves. Supports viewing, purging, and executing history entries.
- **activities:** Lists all running and stopped jobs with PID, command name, and state.
- **ping:** Sends signals to processes using PID, modulo 32, with error feedback on invalid PIDs.
- **fg/bg:** Foreground and background job control.

### 🔗 Redirection & Pipes
- **Input Redirection (`<`):** Redirects standard input from files.
- **Output Redirection (`>`, `>>`):** Redirects standard output to files with overwrite or append mode.
- **Pipes (`|`):** Supports multi-stage pipelines with proper file descriptor management.
- **Combined Usage:** Supports all combinations of pipes and redirections seamlessly.

### 🧑‍💻 Command Execution
- **External Commands:** Executes arbitrary binaries, printing `Command not found!` on errors.
- **Sequential Execution (`;`):** Runs multiple commands in sequence, waiting for each to finish.
- **Background Execution (`&`):** Runs commands asynchronously, printing job info and reporting availability upon completion or abnormal exit.

### ⚙️ Job & Signal Control
- **Job Management:** Tracks background and stopped jobs, integrated with `activities`, `fg`, and `bg`.
- **Signal Handling:** 
  - **Ctrl-C (SIGINT):** Sends SIGINT to foreground process group without exiting the shell.
  - **Ctrl-D (EOF):** Prints `logout`, kills all child processes, and exits cleanly with status 0.
  - **Ctrl-Z (SIGTSTP):** Sends SIGTSTP to foreground process group, stops and backgrounds it, and prints job info.

---

## File Structure


```
shell/
├── Makefile
├── include/
│   ├── activities.h
│   ├── background.h
│   ├── builtin.h
│   ├── command_structures.h
│   ├── executor.h
│   ├── history.h
│   ├── job_control.h
│   ├── my_signal.h
│   ├── my_signals.h
│   ├── parser.h
│   ├── ping_cmd.h
│   ├── prompt.h
│   └── redirection.h
├── src/
│   ├── activities.c
│   ├── background.c
│   ├── builtin.c
│   ├── executor.c
│   ├── history.c
│   ├── job_control.c
│   ├── main.c
│   ├── new_parser.c
│   ├── parser.c
│   ├── ping_cmd.c
│   ├── prompt.c
│   ├── redirection.c
│   ├── signals.c
│   └── shell.out
```

- **`include/`**: Header files for each module.
- **`src/`**: Source files implementing each module.
- **`shell.out`**: Compiled shell binary.

---

## Compilation

To build the shell, run:
```sh
make all
```
This produces `shell.out` in the `shell/` directory, using strict POSIX flags.

---

## Usage

Start the shell with:
```sh
./shell.out
```

You will see a prompt reflecting your user, hostname, and current directory. You can then enter commands per shell syntax.

---

## Notable Implementation Details

- **POSIX Compliance:** Uses only POSIX headers and APIs to ensure portability and standards compliance.
- **Persistent History:** Command history file `.myshell_history` in the user's home directory preserves history across sessions.
- **Robust Job Control:** Accurate tracking of running and stopped jobs, integrated with signal handling for user interactions.
- **Error & Syntax Handling:** All error messages and command feedback strictly adhere to assignment specifications.
- **Modularity:** Each module and feature is separated into dedicated `.c` and `.h` files to promote clarity and maintainability.

---

## Assignment Coverage

This shell fully implements the requirements specified in each assignment part:

- Part A: Prompt, input, and parsing
- Part B: Built-in commands and history
- Part C: Redirection and pipes
- Part D: Sequential and background execution
- Part E: Job control, exotic intrinsics, and signals

---

.


# Networking Mini-Project: Reliable UDP (S.H.A.M. Protocol)

This folder contains the implementation of a reliable UDP protocol (S.H.A.M.) that simulates core TCP functionalities, including connection management, reliable data transfer, flow control, and real-time chat, all over UDP sockets.

## Features Implemented

### 1. S.H.A.M. Packet Structure
- All communication uses UDP datagrams with a custom S.H.A.M. header (`struct sham_header` in [sham.h](networking/sham.h)).
- Header fields: `seq_num`, `ack_num`, `flags` (SYN, ACK, FIN), and `window_size`.

### 2. Connection Management
- **Three-way handshake** for connection establishment (SYN, SYN-ACK, ACK).
- **Four-way handshake** for graceful connection termination (FIN, ACK, FIN, ACK).

### 3. Data Sequencing and Retransmission
- Data is segmented into 1024-byte chunks.
- Implements a **sliding window** protocol (fixed window size, e.g., 10 packets).
- **Cumulative ACKs**: Receiver acknowledges the highest contiguous sequence received.
- **Retransmission Timeout (RTO)**: Sender retransmits packets if ACK not received within 500ms.
- Only lost packets are retransmitted, not all subsequent packets.

### 4. Flow Control
- Receiver advertises available buffer space via `window_size` in every ACK.
- Sender respects receiver's advertised window and does not exceed it.

### 5. Modes of Operation
- **File Transfer Mode**: Client sends a file to the server after handshake. Server saves the file and prints its MD5 checksum on completion.
- **Chat Mode** (`--chat`): Both client and server can send/receive messages in real time. Typing `/quit` initiates connection termination.

### 6. Command-Line Interface
- **Server**: `./server <port> [--chat] [loss_rate]`
- **Client**: 
  - File Transfer: `./client <server_ip> <server_port> <input_file> <output_file_name> [loss_rate]`
  - Chat: `./client <server_ip> <server_port> --chat [loss_rate]`
- Optional `loss_rate` argument simulates packet loss for testing.

### 7. Simulated Packet Loss
- Receiver drops incoming packets based on the `loss_rate` argument to test retransmission logic.

### 8. Verbose Logging
- If `RUDP_LOG=1` is set in the environment, detailed logs are written to `server_log.txt` or `client_log.txt` with microsecond timestamps.
- Log events include handshake steps, data transmission, ACKs, retransmissions, flow control updates, and simulated packet loss.

### 9. MD5 Checksum (File Transfer Mode)
- After successful file transfer, the server computes and prints the MD5 hash in the required format:  
  `MD5: <32-character_lowercase_md5_hash>`

### 10. Compilation
- Uses OpenSSL's libcrypto for MD5 calculation.
- Linux: `gcc server.c -o server -lcrypto` and `gcc client.c -o client -lcrypto`
- macOS: Use `-I` and `-L` flags as described in the project instructions.

## Files

- [client.c](networking/client.c): Client implementation (file transfer and chat).
- [server.c](networking/server.c): Server implementation (file transfer and chat).
- [sham.h](networking/sham.h): S.H.A.M. header struct and protocol constants.
- [makefile](networking/makefile): Build instructions.

## Usage

See the command-line interface section above for usage examples.

---

This implementation meets all the requirements for reliable UDP communication, connection management, retransmission, flow control, chat/file transfer modes, logging, and testing with simulated packet loss.
# xv6 Modifications: System Call & Scheduling Policies

This directory contains a modified version of the xv6 operating system to support a new system call (`getreadcount`) and two additional scheduling policies: First Come First Serve (FCFS) and a simplified Completely Fair Scheduler (CFS). All changes are documented below.

---

## Part A: System Call - `getreadcount`

### What was implemented

- **System Call:**  
  - Added `sys_getreadcount()` to the kernel, which returns the total number of bytes read by all processes via the `read()` syscall since boot.
  - Handles overflow by wrapping the counter to 0.
- **Kernel Changes:**  
  - Modified the implementation of the `read()` syscall to increment a global counter by the number of bytes read on each call.
  - Exposed this counter via the new system call.
- **User Program:**  
  - Added `user/readcount.c` which:
    - Calls `getreadcount()` and prints the initial value.
    - Reads 100 bytes from a file.
    - Calls `getreadcount()` again and verifies the increase.

### Files Modified
- `kernel/syscall.c`, `kernel/syscall.h`, `kernel/sysproc.c`: Registered and implemented the new syscall.
- `kernel/file.c` or `kernel/sysfile.c`: Incremented the global read byte counter in the `read()` implementation.
- `user/readcount.c`: User program to test the syscall.

---

## Part B: Scheduling Policies

### 1. First Come First Serve (FCFS)

- **Policy:**  
  - Scheduler always picks the RUNNABLE process with the earliest creation time.
  - Only switches to a new process when the current one terminates.
- **Implementation:**  
  - Added process creation time to `struct proc` in `kernel/proc.h`.
  - Modified `allocproc()` to set creation time.
  - Modified the scheduler in `kernel/proc.c` to select the process with the smallest creation time.
  - Used preprocessor directives to enable FCFS when compiling with `SCHEDULER=FCFS`.

### 2. Completely Fair Scheduler (CFS)

- **Policy:**  
  - Each process has a "nice" value (priority).
  - Each process tracks its virtual runtime (`vruntime`), which is incremented based on CPU time and normalized by weight (derived from nice value).
  - Scheduler always picks the RUNNABLE process with the smallest `vruntime`.
  - Time slice for each process is calculated as `target_latency / num_runnable`, with a minimum of 3 ticks.
- **Implementation:**  
  - Added `nice`, `weight`, and `vruntime` fields to `struct proc`.
  - Modified process creation and fork logic to initialize these fields.
  - Modified the scheduler in `kernel/proc.c` to:
    - Calculate time slices.
    - Select the process with the lowest `vruntime`.
    - Update `vruntime` after each time slice.
    - Print a log of all runnable processes' PIDs and `vruntime` before each scheduling decision, and indicate which process is chosen.
  - Used preprocessor directives to enable CFS when compiling with `SCHEDULER=CFS`.

### 3. Default (Round Robin)

- If no `SCHEDULER` macro is set, the default round-robin scheduler is used.

### 4. Makefile Changes

- Modified `Makefile` to accept the `SCHEDULER` macro for selecting the scheduling policy at compile time:
  - `make clean; make qemu SCHEDULER=FCFS`
  - `make clean; make qemu SCHEDULER=CFS`
  - `make clean; make qemu` (for round robin)

---

## Testing & Evaluation

- **User Programs:**  
  - `user/readcount.c` tests the new system call.
  - `user/schedulertest.c` (provided) is used to compare scheduling policies.
- **Logging:**  
  - For CFS, the scheduler prints the PID and `vruntime` of all runnable processes before each scheduling decision, and indicates which process is chosen.
- **Performance Comparison:**  
  - Used `schedulertest` to measure and compare average waiting and running times for processes under each policy (Round Robin, FCFS, CFS) on a single CPU.

---

## Patch File

- All changes are summarized in `xv6_modification.patch` for easy review.

---

## How to Build and Run

1. **Clone the repository and enter the directory:**
   ```sh
   git clone <repo-url>
   cd xv6
   ```

2. **Build and run with a specific scheduler:**
   - **FCFS:**  
     `make clean; make qemu SCHEDULER=FCFS`
   - **CFS:**  
     `make clean; make qemu SCHEDULER=CFS`
   - **Default (Round Robin):**  
     `make clean; make qemu`

3. **Test the system call:**
   - In xv6, run:  
     `readcount`

4. **Test and compare schedulers:**
   - In xv6, run:  
     `schedulertest`

---

## Summary of Changes

- Added a global read byte counter and a new syscall (`getreadcount`).
- Implemented FCFS and CFS scheduling policies, selectable at compile time.
- Added logging for CFS scheduling decisions.
- Provided a user program to test the new syscall.
- Updated the Makefile for scheduler selection.

---

## Report

- **System call and scheduler changes** are explained above.
- **CFS logging** allows verification of correct scheduling.
- **Performance comparison** can be obtained by running `schedulertest` under each policy and comparing the output for average waiting and running times.

---

