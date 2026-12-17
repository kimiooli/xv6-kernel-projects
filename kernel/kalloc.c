#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[];

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
  uint64 refs[(PHYSTOP - KERNBASE) / PGSIZE];
} kmem;

// Convert a physical address to its reference counter index.
static uint64
refindex(uint64 pa)
{
  if (pa % PGSIZE != 0 ||
      pa < (uint64)end ||
      pa >= PHYSTOP)
    panic("refindex");

  return (pa - KERNBASE) / PGSIZE;
}

void
kinit(void)
{
  initlock(&kmem.lock, "kmem");
  freerange(end, (void *)PHYSTOP);
}

// Initially, every free page has zero references.
void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  struct run *r;

  p = (char *)PGROUNDUP((uint64)pa_start);

  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE) {
    memset(p, 1, PGSIZE);
    r = (struct run *)p;

    acquire(&kmem.lock);

    kmem.refs[refindex((uint64)p)] = 0;
    r->next = kmem.freelist;
    kmem.freelist = r;

    release(&kmem.lock);
  }
}

// Increase the reference count of an allocated page.
void
kinc_pageref(uint64 pa)
{
  uint64 idx = refindex(pa);

  acquire(&kmem.lock);

  if (kmem.refs[idx] == 0)
    panic("kinc_pageref: free page");

  kmem.refs[idx]++;

  release(&kmem.lock);
}

// Read the reference count of an allocated page.
uint64
kpageref(uint64 pa)
{
  uint64 idx = refindex(pa);
  uint64 refs;

  acquire(&kmem.lock);

  refs = kmem.refs[idx];

  if (refs == 0)
    panic("kpageref: free page");

  release(&kmem.lock);

  return refs;
}

// Release a reference. Free the page only at zero.
void
kfree(void *pa)
{
  struct run *r;
  uint64 idx = refindex((uint64)pa);

  acquire(&kmem.lock);

  if (kmem.refs[idx] == 0)
    panic("kfree: zero refs");

  kmem.refs[idx]--;

  if (kmem.refs[idx] != 0) {
    release(&kmem.lock);
    return;
  }

  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;
  r->next = kmem.freelist;
  kmem.freelist = r;

  release(&kmem.lock);
}

// Allocate one physical page with one reference.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);

  r = kmem.freelist;

  if (r) {
    uint64 idx = refindex((uint64)r);

    if (kmem.refs[idx] != 0)
      panic("kalloc: nonzero refs");

    kmem.freelist = r->next;
    kmem.refs[idx] = 1;
  }

  release(&kmem.lock);

  if (r)
    memset((char *)r, 5, PGSIZE);

  return (void *)r;
}

// HW5: count free physical pages.
int
freemem(void)
{
  struct run *r;
  int count = 0;

  acquire(&kmem.lock);

  for (r = kmem.freelist; r != 0; r = r->next)
    count++;

  release(&kmem.lock);

  return count;
}
