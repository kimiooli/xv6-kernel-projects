# xv6 Virtual Memory Extensions

Virtual memory management extensions for the MIT
xv6 RISC-V teaching operating system, developed as
part of the Operating Systems course at Sharif
University of Technology.

This project explores physical memory allocation,
virtual address translation, memory protection,
shared memory, page-fault handling, and efficient
process creation through Copy-on-Write.

## Project Overview

| Component | Purpose |
|---|---|
| Page Table Inspection | Examine virtual-to-physical address mappings |
| Memory Monitoring | Track available physical memory |
| Memory Protection | Modify page access permissions |
| Shared Memory | Enable memory sharing between processes |
| Lazy Allocation | Allocate physical memory on demand |
| Copy-on-Write | Defer memory duplication during fork |
| Reference Counting | Manage shared physical page lifetimes |

## Virtual Memory Management

### Page Table Inspection

The project extends xv6 with an interface for
inspecting process page tables and examining
virtual addresses, physical addresses, and
page-table entry flags.

### Memory Protection

Memory protection mechanisms allow modification
of page access permissions.

The implementation explores read, write, and
execute permissions through page-table entries.

### Shared Memory

Shared memory support allows multiple processes
to access common physical memory regions.

The implementation provides interfaces for
creating, attaching, detaching, and managing
shared memory segments.

### Lazy Allocation

Physical memory allocation is deferred until
a process accesses a virtual memory page.

Page faults are used to allocate and initialize
physical pages on demand.

## Copy-on-Write Fork

A conventional fork implementation duplicates
the parent's physical memory during process
creation.

Copy-on-Write allows the parent and child to
initially share physical pages, reducing
unnecessary allocations.

Originally writable private pages are marked
as read-only and identified using a dedicated
Copy-on-Write flag.

When a write occurs, the kernel handles the
page fault and allocates a private copy if the
physical page is still shared.

### Key Mechanisms

- Physical page reference counting
- Read-only shared mappings
- Copy-on-Write page-table entries
- Write-fault handling
- Private page allocation on demand
- Kernel-to-user memory copying
- Shared memory compatibility
- TLB synchronization

### Memory Sharing Example

Before a write, parent and child share a
physical page.

```text
Parent virtual page ──┐
                      ├── Physical Page A
Child virtual page ───┘
```

After the child modifies the page:

```text
Parent virtual page ───── Physical Page A

Child virtual page ────── Physical Page B
```

The parent retains its original data while
the child receives an independent copy.

## Extended System Calls

| System Call | Description |
|---|---|
| freemem | Report available physical memory |
| pgtbl | Inspect page-table entries |
| mprotect | Modify memory access permissions |
| shmget | Create or obtain a shared memory segment |
| shmat | Attach a shared memory segment |
| shmdt | Detach a shared memory segment |
| shmctl | Manage shared memory segments |

## Implementation Structure

| File | Responsibility |
|---|---|
| kernel/vm.c | Virtual memory and page-fault handling |
| kernel/kalloc.c | Physical page allocation and reference counting |
| kernel/shm.c | Shared memory management |
| kernel/defs.h | Kernel function declarations |
| kernel/hw5.h | Virtual memory definitions |
| kernel/hw6.h | Copy-on-Write definitions |
| kernel/syscall.c | System call dispatch |
| kernel/syscall.h | System call numbers |
| user/hw5_demo.c | Virtual memory demonstration |
| user/hw6_demo.c | Copy-on-Write demonstration |

## Technologies

- C
- RISC-V
- xv6
- QEMU
- GNU Make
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

After xv6 boots, run the demonstration programs
from the xv6 shell.

### Virtual Memory Demonstration

```sh
hw5_demo
```

### Copy-on-Write Demonstration

```sh
hw6_demo
```

To exit QEMU, press Ctrl+A followed by X.

## Validation Goals

- Inspect virtual-to-physical page mappings.
- Verify memory protection behavior.
- Examine physical memory usage before and
  after allocation.
- Verify memory sharing between processes.
- Observe deferred physical memory allocation.
- Verify page sharing immediately after fork.
- Observe private page allocation after writes.
- Check physical memory reclamation.

## Documentation

- [Copy-on-Write implementation](docs/06-copy-on-write.md)

## Academic Context

Operating Systems

Department of Computer Engineering

Sharif University of Technology

Developed as part of collaborative undergraduate
coursework.

## Acknowledgements

This project extends the MIT xv6 RISC-V teaching
operating system.

Original repository:
https://github.com/mit-pdos/xv6-riscv

The original xv6 license and copyright notices
are preserved.

The repository contains a curated snapshot of
the academic extensions. University grading
scripts and submission archives are excluded.
