# xv6 Kernel Projects

A collection of operating system extensions developed
on top of the MIT xv6 RISC-V teaching operating system
as part of the Operating Systems course at Sharif
University of Technology.

This project explores kernel-level programming,
process management, concurrency, CPU scheduling,
virtual memory, and memory-efficient process creation.

## Project Overview

| Module | Topics |
|---|---|
| System Calls | Kernel interfaces and system call dispatch |
| Process Management | Processes, IPC and process monitoring |
| User-Level Threads | Context switching and cooperative scheduling |
| CPU Scheduling | Priority-based scheduling |
| Virtual Memory | Page tables, memory protection and shared memory |
| Copy-on-Write | Reference counting and page-fault handling |

## 1. System Calls

Extension of the xv6 system call interface through
the implementation of a custom arithmetic system call.

### Features

- System call registration and dispatch
- Kernel and user-space interfaces
- System call argument handling
- User-space testing

Example:

```sh
power 2 10
```

Expected output:

```text
1024
```

## 2. Process Management

Exploration of process creation, termination,
inter-process communication, and process monitoring.

### Features

- Process creation using fork
- Parent-child synchronization
- Inter-process communication using pipes
- Process lifetime tracking
- Process information retrieval
- Process tree termination

### System Calls

| System Call | Purpose |
|---|---|
| getpinfo | Retrieve active process information |
| killtree | Terminate a process and its descendants |

## 3. User-Level Threads

Implementation of a cooperative user-level
threading library with RISC-V context switching.

### Features

- User-level thread creation
- Independent thread stacks
- Cooperative scheduling
- Round-robin thread selection
- Register preservation and restoration
- Assembly-level context switching

The context-switching mechanism preserves the
stack pointer, return address, and callee-saved
registers.

## 4. Priority Scheduling

Extension of the xv6 scheduler to support
priority-based process selection.

### Features

- Configurable process priorities
- Priority values between 0 and 100
- Highest-priority runnable process selection
- Round-robin scheduling among equal priorities

### System Calls

| System Call | Purpose |
|---|---|
| setpriority | Modify process priority |
| getpriority | Retrieve process priority |

## 5. Virtual Memory

Exploration of virtual memory management and
physical memory allocation in xv6.

### Features

- Page-table inspection
- Virtual-to-physical address translation
- Memory protection
- Shared memory
- Lazy physical memory allocation
- Page-fault handling
- Free memory monitoring

## 6. Copy-on-Write Fork

Implementation of Copy-on-Write (COW) to reduce
unnecessary physical memory duplication during fork.

The parent and child initially share physical pages.
Originally writable pages are marked as read-only
with a COW flag.

When a process attempts to modify a shared COW page,
the kernel handles the resulting page fault and
creates a private copy when necessary.

### Features

- Physical page reference counting
- Copy-on-Write page-table entries
- Write-fault handling
- Deferred physical page allocation
- Kernel-to-user memory copying
- Compatibility with lazy allocation
- Shared memory preservation
- TLB synchronization

## Key Kernel Components

| File | Responsibility |
|---|---|
| kernel/proc.c | Process management and scheduling |
| kernel/proc.h | Process metadata |
| kernel/vm.c | Virtual memory management |
| kernel/kalloc.c | Physical memory allocation |
| kernel/trap.c | Trap and page-fault handling |
| kernel/syscall.c | System call dispatch |
| kernel/sysproc.c | Process-related system calls |
| kernel/shm.c | Shared memory management |
| user/uthread.c | User-level threading |
| user/uthread_switch.S | Assembly context switching |

## Technologies

- C
- RISC-V Assembly
- xv6
- QEMU
- GNU Make
- Git
- Linux / WSL

## Build Requirements

- RISC-V GCC cross-compiler
- RISC-V binutils
- QEMU with RISC-V support
- GNU Make
- Perl

## Building and Running

From the repository root:

```sh
make clean
make CPUS=1 qemu
```

To exit QEMU, press Ctrl+A followed by X.

## Academic Context

Operating Systems
Department of Computer Engineering
Sharif University of Technology

Developed as part of undergraduate coursework.

## Acknowledgements

This project extends the MIT xv6 RISC-V
teaching operating system.

Original repository:
https://github.com/mit-pdos/xv6-riscv

The original xv6 license and copyright notices
are preserved.

The repository documents academic extensions to
the original operating system.