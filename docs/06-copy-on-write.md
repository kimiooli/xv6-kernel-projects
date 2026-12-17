# Copy-on-Write Fork

## Motivation

A conventional fork implementation duplicates
the parent's physical memory pages when creating
a child process.

This approach may waste memory when the child
immediately executes another program or when
most pages remain unchanged.

Copy-on-Write defers page duplication until a
shared page is modified.

## Implementation

### 1. Reference Counting

A reference counter tracks the number of mappings
that share each physical page.

A physical page is returned to the free list
only when its reference count reaches zero.

Relevant file:

- `kernel/kalloc.c`

### 2. Page Table Modification

During fork, writable pages are mapped into the
child's address space without immediately copying
their physical contents.

The writable permission is removed and a COW flag
is added to the relevant page-table entries.

Relevant function:

- `uvmcopy()`

### 3. Page Fault Handling

When a process writes to a COW page:

1. Validate the virtual address and page permissions.
2. Check the physical page reference count.
3. Allocate a private page if the original is shared.
4. Copy the original contents when required.
5. Update the page-table entry.
6. Restore writable permission.
7. Update reference counts and synchronize the TLB.

If the process is the sole remaining owner, writable
permission can be restored without copying the page.

### 4. Kernel Writes

The `copyout()` implementation must also handle
Copy-on-Write pages when copying data from the
kernel into user memory.

### 5. Shared Memory Compatibility

Explicitly shared memory pages must retain their
shared semantics across fork.

The implementation distinguishes shared-memory
mappings from Copy-on-Write mappings.

## Page Table Flags

| Flag | Purpose |
|---|---|
| PTE_W | Writable page |
| PTE_COW | Copy-on-Write mapping |
| PTE_SHM | Explicit shared memory mapping |

## Validation Goals

- Verify shared physical addresses after fork.
- Verify private allocation after a write.
- Preserve read-only memory protection.
- Confirm reference-count correctness.
- Check lazy allocation compatibility.
- Check shared memory behavior.
- Verify memory reclamation after process exit.
