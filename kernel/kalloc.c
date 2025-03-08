// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

#define PAGENUM ((PGROUNDUP(PHYSTOP) - PGROUNDUP(KERNBASE)) / PGSIZE)
#define PAGEID(pa) ((PGROUNDUP(pa) - PGROUNDUP(KERNBASE)) / PGSIZE)

struct {
  uint32 refs[PAGENUM];
  struct spinlock lock;
} pagerefs;

void
kinit()
{
  initlock(&pagerefs.lock, "pagerefs");
  for (uint32 i = 0; i < PAGENUM; i++) {
    pagerefs.refs[i] = 0;
  }
  initlock(&kmem.lock, "kmem");
  freerange(end, (void*)PHYSTOP);
}

int inc_page_ref(uint64 pa) {
  int ret = 0;
  acquire(&pagerefs.lock);
  uint64 idx = PAGEID(pa);
  pagerefs.refs[idx] += 1;
  ret = pagerefs.refs[idx];
  release(&pagerefs.lock);
  return ret;
}

int dec_page_ref(uint64 pa) {
  int ret = 0;
  acquire(&pagerefs.lock);
  uint64 idx = PAGEID(pa);
  pagerefs.refs[idx] -= 1;
  ret = pagerefs.refs[idx];
  release(&pagerefs.lock);
  return ret;
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE) {
    pagerefs.refs[PAGEID((uint64)p)] = 1;
    kfree(p);
  }
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;
  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");
  int ref = dec_page_ref((uint64)pa);
  if (ref < 0) {
    panic("dec_page_ref");
  } else {
    if (ref == 0) {
      // Fill with junk to catch dangling refs.
      memset((void*)pa, 1, PGSIZE);
      r = (struct run*)pa;
      acquire(&kmem.lock);
      r->next = kmem.freelist;
      kmem.freelist = r;
      release(&kmem.lock);
    }
  }
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r) {
    kmem.freelist = r->next;
  }
  release(&kmem.lock);

  if(r) {
    (void)inc_page_ref((uint64)r);
    memset((char*)r, 5, PGSIZE); // fill with junk
  }
  return (void*)r;
}
