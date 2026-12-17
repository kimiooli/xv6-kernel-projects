#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/hw5.h"
#include "user/user.h"

#define MAXENTS 512

static struct pgtbl_ent ents[MAXENTS];

static void
show_page(uint64 va)
{
  int n = pgtbl(getpid(), ents, MAXENTS);

  if (n < 0) {
    printf("pgtbl failed\n");
    return;
  }

  for (int i = 0; i < n; i++) {
    if (ents[i].va == va) {
      printf("VA=%p PA=%p flags=%p\n",
             (void *)ents[i].va, (void *)ents[i].pa, (void *)ents[i].flags);
      return;
    }
  }

  printf("VA=%p: not mapped\n", (void *)va);
}

int
main(void)
{
  int n, pid, status, id;
  int before, after;
  char *p, *q, *shared;

  printf("\n=== 1. PAGE TABLE ===\n");

  n = pgtbl(getpid(), ents, MAXENTS);

  if (n < 0)
    exit(1);

  printf("Total mappings: %d\n", n);

  for (int i = 0; i < n; i++) {
    printf("VA=%p PA=%p flags=%p\n",
           (void *)ents[i].va, (void *)ents[i].pa, (void *)ents[i].flags);
  }

  printf("\n=== 2. LAZY ALLOCATION ===\n");

  before = freemem();
  p = sbrklazy(2 * PGSIZE);

  if (p == SBRK_ERROR)
    exit(1);

  printf("Free pages before access: %d\n", freemem());

  show_page((uint64)p);
  show_page((uint64)p + PGSIZE);

  printf("Writing to first lazy page...\n");
  p[0] = 'L';

  show_page((uint64)p);
  show_page((uint64)p + PGSIZE);

  printf("Free pages after access: %d\n", freemem());
  printf("Consumed pages: %d\n", before - freemem());

  sbrk(-2 * PGSIZE);

  printf("\n=== 3. MEMORY PROTECTION ===\n");

  q = sbrk(PGSIZE);

  if (q == SBRK_ERROR)
    exit(1);

  q[0] = 'A';

  printf("Before mprotect:\n");
  show_page((uint64)q);

  if (mprotect(q, PGSIZE, PROT_READ) < 0)
    exit(1);

  printf("After mprotect(PROT_READ):\n");
  show_page((uint64)q);

  pid = fork();

  if (pid < 0)
    exit(1);

  if (pid == 0) {
    printf("Child tries to write to read-only page...\n");
    ((volatile char *)q)[0] = 'B';
    exit(0);
  }

  wait(&status);

  printf("Child exit status: %d\n", status);
  printf("Parent page value: %c\n", q[0]);

  if (status != -1)
    exit(1);

  mprotect(q, PGSIZE, PROT_READ | PROT_WRITE);
  sbrk(-PGSIZE);

  printf("\n=== 4. SHARED MEMORY ===\n");

  before = freemem();

  printf("Free pages before shmget: %d\n", before);

  id = shmget(IPC_PRIVATE, 2 * PGSIZE, IPC_CREAT);

  if (id < 0)
    exit(1);

  after = freemem();

  printf("Segment ID: %d\n", id);
  printf("Free pages after shmget: %d\n", after);

  shared = shmat(id, 0);

  if (shared == (char *)-1)
    exit(1);

  shared[0] = 'P';

  printf("Parent writes: %c\n", shared[0]);

  pid = fork();

  if (pid < 0)
    exit(1);

  if (pid == 0) {
    printf("Child reads: %c\n", shared[0]);
    shared[0] = 'C';
    printf("Child writes: %c\n", shared[0]);
    exit(0);
  }

  wait(&status);

  printf("Parent reads after child: %c\n", shared[0]);

  printf("Shared page mapping:\n");
  show_page((uint64)shared);

  if (shmdt(shared) < 0)
    exit(1);

  before = freemem();

  printf("\n=== 5. SHARED MEMORY CLEANUP ===\n");
  printf("Free pages before IPC_RMID: %d\n", before);

  if (shmctl(id, IPC_RMID, 0) < 0)
    exit(1);

  after = freemem();

  printf("Free pages after IPC_RMID: %d\n", after);
  printf("Released segment pages: %d\n", after - before);

  printf("\n=== DEMO COMPLETED ===\n");

  exit(0);
}
