#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "hw5.h"

// A shared segment owns its physical pages.
struct shm_segment {
  int used;
  int key;
  int npages;
  int deleted;
  int natt;
  uint64 pages[NSHMPAGES];
};

static struct shm_segment shmsegs[NSHM];
static struct spinlock shmlock;

void
shminit(void)
{
  initlock(&shmlock, "shm");
  memset(shmsegs, 0, sizeof(shmsegs));
}

// Free a segment. Caller must hold shmlock.
static void
shm_destroy(struct shm_segment *s)
{
  for (int i = 0; i < s->npages; i++) {
    if (s->pages[i] != 0)
      kfree((void *)s->pages[i]);
  }

  memset(s, 0, sizeof(*s));
}

// Create a shared segment or look up an existing key.
int
shmget(int key, int size, int flags)
{
  int id = -1;
  int npages;
  struct shm_segment *s;

  if (size <= 0 || size > NSHMPAGES * PGSIZE)
    return -1;

  npages = (size + PGSIZE - 1) / PGSIZE;

  acquire(&shmlock);

  // Look up an existing non-private segment.
  if (key != IPC_PRIVATE) {
    for (int i = 0; i < NSHM; i++) {
      s = &shmsegs[i];

      if (s->used && !s->deleted && s->key == key) {
        if ((flags & IPC_CREAT) && (flags & IPC_EXCL)) {
          release(&shmlock);
          return -1;
        }

        release(&shmlock);
        return i;
      }
    }

    if (!(flags & IPC_CREAT)) {
      release(&shmlock);
      return -1;
    }
  }

  // Find an unused segment slot.
  for (int i = 0; i < NSHM; i++) {
    if (!shmsegs[i].used) {
      id = i;
      break;
    }
  }

  if (id < 0) {
    release(&shmlock);
    return -1;
  }

  s = &shmsegs[id];

  memset(s, 0, sizeof(*s));
  s->used = 1;
  s->key = key;
  s->npages = npages;

  // Allocate and initialize the physical pages.
  for (int i = 0; i < npages; i++) {
    char *mem = kalloc();

    if (mem == 0) {
      shm_destroy(s);
      release(&shmlock);
      return -1;
    }

    memset(mem, 0, PGSIZE);
    s->pages[i] = (uint64)mem;
  }

  release(&shmlock);
  return id;
}

// Check whether a shared-memory virtual range is available.
static int
shm_range_free(struct proc *p, uint64 va, int npages)
{
  uint64 len = (uint64)npages * PGSIZE;
  uint64 end = va + len;

  if (va % PGSIZE != 0 ||
      va < SHM_BASE ||
      va < PGROUNDUP(p->sz) ||
      end < va ||
      end > SHM_END)
    return 0;

  for (uint64 a = va; a < end; a += PGSIZE) {
    if (ismapped(p->pagetable, a))
      return 0;
  }

  return 1;
}

// Attach a segment to the current process.
uint64
shmat(int shmid, uint64 addr)
{
  struct proc *p = myproc();
  struct shm_segment *s;
  int slot = -1;
  uint64 va = addr;

  if (shmid < 0 || shmid >= NSHM)
    return (uint64)-1;

  acquire(&shmlock);

  s = &shmsegs[shmid];

  if (!s->used || s->deleted)
    goto fail;

  // Find a free attachment slot.
  for (int i = 0; i < NSHMATT; i++) {
    if (!p->shm[i].used) {
      slot = i;
      break;
    }
  }

  if (slot < 0)
    goto fail;

  // If addr is zero, find an available virtual range.
  if (va == 0) {
    va = SHM_BASE;

    if (va < PGROUNDUP(p->sz))
      va = PGROUNDUP(p->sz);

    while (va < SHM_END) {
      if (shm_range_free(p, va, s->npages))
        break;

      va += PGSIZE;
    }
  }

  if (!shm_range_free(p, va, s->npages))
    goto fail;

  // Map existing physical pages, without allocating new ones.
  for (int i = 0; i < s->npages; i++) {
    if (mappages(p->pagetable,
                 va + (uint64)i * PGSIZE,
                 PGSIZE,
                 s->pages[i],
                 PTE_R | PTE_W | PTE_U | PTE_SHM) < 0) {

      if (i > 0)
        uvmunmap(p->pagetable, va, i, 0);

      goto fail;
    }
  }

  p->shm[slot].used = 1;
  p->shm[slot].shmid = shmid;
  p->shm[slot].va = va;
  p->shm[slot].npages = s->npages;

  s->natt++;

  sfence_vma();
  release(&shmlock);
  return va;

fail:
  release(&shmlock);
  return (uint64)-1;
}

// Drop an attachment. Caller must hold shmlock.
static void
shm_detach_slot(struct proc *p, int slot)
{
  struct shm_attachment *a = &p->shm[slot];
  struct shm_segment *s = &shmsegs[a->shmid];

  // Remove mappings, but do not free the physical pages.
  uvmunmap(p->pagetable, a->va, a->npages, 0);

  memset(a, 0, sizeof(*a));

  s->natt--;

  if (s->deleted && s->natt == 0)
    shm_destroy(s);
}

// Detach the mapping at the exact supplied virtual address.
int
shmdt(uint64 addr)
{
  struct proc *p = myproc();

  acquire(&shmlock);

  for (int i = 0; i < NSHMATT; i++) {
    if (p->shm[i].used && p->shm[i].va == addr) {
      shm_detach_slot(p, i);

      sfence_vma();
      release(&shmlock);
      return 0;
    }
  }

  release(&shmlock);
  return -1;
}

// Mark a shared segment for deletion.
int
shmctl(int shmid, int cmd, uint64 buf)
{
  struct shm_segment *s;

  (void)buf;

  if (cmd != IPC_RMID ||
      shmid < 0 || shmid >= NSHM)
    return -1;

  acquire(&shmlock);

  s = &shmsegs[shmid];

  if (!s->used) {
    release(&shmlock);
    return -1;
  }

  s->deleted = 1;

  if (s->natt == 0)
    shm_destroy(s);

  release(&shmlock);
  return 0;
}

// Inherit the parent's shared mappings during fork.
int
shm_fork(struct proc *parent, struct proc *child)
{
  acquire(&shmlock);

  for (int i = 0; i < NSHMATT; i++) {
    struct shm_attachment *a = &parent->shm[i];

    if (!a->used)
      continue;

    struct shm_segment *s = &shmsegs[a->shmid];

    for (int j = 0; j < a->npages; j++) {
      uint64 va = a->va + (uint64)j * PGSIZE;

      if (mappages(child->pagetable,
                   va,
                   PGSIZE,
                   s->pages[j],
                   PTE_R | PTE_W | PTE_U | PTE_SHM) < 0) {

        if (j > 0)
          uvmunmap(child->pagetable, a->va, j, 0);

        // Previous completed attachments are cleaned by freeproc.
        release(&shmlock);
        return -1;
      }
    }

    child->shm[i] = *a;
    s->natt++;
  }

  release(&shmlock);
  return 0;
}

// Remove all shared-memory attachments from a process.
void
shm_exit(struct proc *p)
{
  acquire(&shmlock);

  for (int i = 0; i < NSHMATT; i++) {
    if (p->shm[i].used)
      shm_detach_slot(p, i);
  }

  sfence_vma();
  release(&shmlock);
}
