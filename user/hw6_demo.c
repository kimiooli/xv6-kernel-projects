#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/hw6.h"
#include "user/user.h"

#define MAXENTS 512
#define NPAGES 64

static struct pgtbl_ent ents[MAXENTS];

static uint64
pa_of(uint64 va)
{
  int n = pgtbl(getpid(), ents, MAXENTS);

  for(int i = 0; i < n; i++)
    if(ents[i].va == va)
      return ents[i].pa;

  return 0;
}

static int
mapped_in(uint64 base, uint64 len)
{
  int n = pgtbl(getpid(), ents, MAXENTS);
  int count = 0;

  for(int i = 0; i < n; i++)
    if(ents[i].va >= base &&
       ents[i].va < base + len)
      count++;

  return count;
}

static void
cow_demo(void)
{
  int pid;
  char *p = sbrk(PGSIZE);

  printf("\n=== 1. COPY-ON-WRITE ===\n");

  p[0] = 'A';

  printf("Parent before fork: PA=%p value=%c\n",
         (void *)pa_of((uint64)p), p[0]);

  pid = fork();

  if(pid == 0){
    printf("Child before write: PA=%p value=%c\n",
           (void *)pa_of((uint64)p), p[0]);

    p[0] = 'B';

    printf("Child after write:  PA=%p value=%c\n",
           (void *)pa_of((uint64)p), p[0]);

    exit(0);
  }

  wait(0);

  printf("Parent after child: PA=%p value=%c\n",
         (void *)pa_of((uint64)p), p[0]);

  p[0] = 'C';

  printf("Parent after write: PA=%p value=%c\n",
         (void *)pa_of((uint64)p), p[0]);
}

static void
memory_demo(void)
{
  int ack[2], go[2];
  int pid;
  char c = 1;

  printf("\n=== 2. FREE MEMORY ===\n");

  char *p = sbrk(NPAGES * PGSIZE);

  for(int i = 0; i < NPAGES; i++)
    p[i * PGSIZE] = 'A';

  pipe(ack);
  pipe(go);

  int before = freemem();

  printf("Before fork:       %d free pages\n",
         before);

  pid = fork();

  if(pid == 0){
    close(ack[0]);
    close(go[1]);

    write(ack[1], &c, 1);
    read(go[0], &c, 1);

    for(int i = 0; i < NPAGES; i++)
      p[i * PGSIZE] = 'B';

    write(ack[1], &c, 1);
    read(go[0], &c, 1);

    exit(0);
  }

  close(ack[1]);
  close(go[0]);

  read(ack[0], &c, 1);

  int shared = freemem();

  printf("After fork:        %d free pages\n",
         shared);
  printf("Fork cost:         %d pages\n",
         before - shared);

  write(go[1], &c, 1);
  read(ack[0], &c, 1);

  int written = freemem();

  printf("After child write: %d free pages\n",
         written);
  printf("Write cost:        %d pages\n",
         shared - written);

  write(go[1], &c, 1);

  close(ack[0]);
  close(go[1]);

  wait(0);

  int after = freemem();

  printf("After child exit:  %d free pages\n",
         after);
  printf("Parent value:      %c\n", p[0]);
}

static void
lazy_demo(void)
{
  printf("\n=== 3. LAZY ALLOCATION ===\n");

  int before = freemem();

  char *p = sbrklazy(4 * PGSIZE);

  printf("Before reservation: %d free pages\n",
         before);

  printf("After reservation:  %d free pages\n",
         freemem());

  printf("Mapped pages: %d\n",
         mapped_in((uint64)p, 4 * PGSIZE));

  printf("First read value: %d\n",
         (int)p[0]);

  printf("After first touch:  %d free pages\n",
         freemem());

  printf("Mapped pages: %d\n",
         mapped_in((uint64)p, 4 * PGSIZE));

  for(int i = 1; i < 4; i++){
    p[i * PGSIZE] = i;

    printf("Touch page %d: free=%d mapped=%d\n",
           i + 1,
           freemem(),
           mapped_in((uint64)p, 4 * PGSIZE));
  }
}

int
main(void)
{
  cow_demo();
  memory_demo();
  lazy_demo();

  printf("\n=== DEMO FINISHED ===\n");
  exit(0);
}
