xv6 is a re-implementation of Dennis Ritchie's and Ken Thompson's Unix
Version 6 (v6).  xv6 loosely follows the structure and style of v6,
but is implemented for a modern RISC-V multiprocessor using ANSI C.

ACKNOWLEDGMENTS

xv6 is inspired by John Lions's Commentary on UNIX 6th Edition (Peer
to Peer Communications; ISBN: 1-57398-013-7; 1st edition (June 14,
2000)).  See also https://pdos.csail.mit.edu/6.1810/, which provides
pointers to on-line resources for v6.

The following people have made contributions: Russ Cox (context switching,
locking), Cliff Frey (MP), Xiao Yu (MP), Nickolai Zeldovich, and Austin
Clements.

We are also grateful for the bug reports and patches contributed by
Abhinavpatel00, Takahiro Aoyagi, Marcelo Arroyo, Hirbod Behnam, Silas
Boyd-Wickizer, Anton Burtsev, carlclone, Ian Chen, clivezeng, Dan
Cross, Cody Cutler, Mike CAT, Tej Chajed, Asami Doi,Wenyang Duan,
echtwerner, eyalz800, Nelson Elhage, Saar Ettinger, Alice Ferrazzi,
Nathaniel Filardo, flespark, Peter Froehlich, Yakir Goaron, Shivam
Handa, Matt Harvey, Bryan Henry, jaichenhengjie, Jim Huang, Matúš
Jókay, John Jolly, Alexander Kapshuk, Anders Kaseorg, kehao95,
Wolfgang Keller, Jungwoo Kim, Jonathan Kimmitt, Eddie Kohler, Vadim
Kolontsov, Austin Liew, l0stman, Pavan Maddamsetti, Imbar Marinescu,
Yandong Mao, Matan Shabtay, Hitoshi Mitake, Carmi Merimovich,
mes900903, Mark Morrissey, mtasm, Joel Nider, Hayato Ohhashi,
OptimisticSide, papparapa, phosphagos, Harry Porter, Greg Price, Zheng
qhuo, Quancheng, RayAndrew, Jude Rich, segfault, Ayan Shafqat, Eldar
Sehayek, Yongming Shen, Fumiya Shigemitsu, snoire, Taojie, Cam Tenny,
tyfkda, Warren Toomey, Stephen Tu, Alissa Tung, Rafael Ubal, unicornx,
Amane Uehara, Pablo Ventura, Luc Videau, Xi Wang, WaheedHafez, Keiichi
Watanabe, Lucas Wolf, Nicolas Wolovick, wxdao, Grant Wu, x653, Andy
Zhang, Jindong Zhang, Icenowy Zheng, ZhUyU1997, and Zou Chang Wei.

ERROR REPORTS

Please send errors and suggestions to Frans Kaashoek and Robert Morris
(kaashoek,rtm@mit.edu).  The main purpose of xv6 is as a teaching
operating system for MIT's 6.1810, so we are more interested in
simplifications and clarifications than new features.

BUILDING AND RUNNING XV6

You will need a RISC-V "newlib" tool chain from
https://github.com/riscv/riscv-gnu-toolchain, and qemu compiled for
riscv64-softmmu.  Once they are installed, and in your shell
search path, you can run "make qemu".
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

This README documents all modifications and how to test them for
