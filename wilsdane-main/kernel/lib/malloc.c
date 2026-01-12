#include <barelib.h>
#include "../include/malloc.h"
#include <thread.h>

alloc_t* freelist;

/* Initializes the freelist with one large free block covering the whole heap */
void init_heap(void) {
  freelist = (alloc_t*)&mem_start;
  freelist->size = (uint64)(get_stack(NTHREADS)) - (uint64)&mem_start - sizeof(alloc_t);
  freelist->state = M_FREE;
  freelist->next = NULL;

  kprintf("init_heap: freelist at %p, size = %llu\n", freelist, freelist->size);
}

/* First Fit malloc with correct split and freelist update */
void* malloc(uint64 size) {
    alloc_t* prev = NULL;
    alloc_t* curr = freelist;
  
    while (curr) {
        if (curr->state == M_FREE && curr->size >= size) {
  
            if (curr->size >= size + sizeof(alloc_t)) {
                // Split
                alloc_t* split = (alloc_t*)((byte*)(curr + 1) + size);
  
                split->size = curr->size - size - sizeof(alloc_t);
                split->state = M_FREE;
                split->next = curr->next;
  
                curr->size = size;
                curr->state = M_USED;
  
                if (prev == NULL)
                    freelist = split;
                else
                    prev->next = split;
  
                //kprintf("malloc: split block -> alloc at %p (size %llu), split at %p (size %llu)\n",
                        //curr, curr->size, split, split->size);
  
            } else {
                // Perfect fit
                curr->state = M_USED;
  
                if (prev == NULL)
                    freelist = curr->next;
                else
                    prev->next = curr->next;
  
                //kprintf("malloc: perfect fit -> alloc at %p (size %llu)\n",
                        //curr, curr->size);
            }
  
            return (void*)(curr + 1); // Return pointer to memory after header
        }
  
        prev = curr;
        curr = curr->next;
    }
  
    //kprintf("malloc: allocation failed for size %llu\n", size);
    return NULL;
  }


/* Free a block and coalesce with adjacent free blocks */
void free(void* addr) {
  if (!addr) return;

  alloc_t* block = ((alloc_t*)addr) - 1;
  block->state = M_FREE;

  //kprintf("free: freeing block at %p (size %llu)\n", block, block->size);

  // Insert into freelist sorted by address
  if (!freelist || block < freelist) {
      block->next = freelist;
      freelist = block;
  } else {
      alloc_t* curr = freelist;
      while (curr->next && curr->next < block)
          curr = curr->next;
      block->next = curr->next;
      curr->next = block;
  }

  // Coalesce with next
  if (block->next &&
      (char*)block + sizeof(alloc_t) + block->size == (char*)block->next) {
      //kprintf("free: coalescing with next at %p (size %llu)\n", block->next, block->next->size);
      block->size += sizeof(alloc_t) + block->next->size;
      block->next = block->next->next;
  }

  // Coalesce with previous
  if (freelist != block) {
      alloc_t* curr = freelist;
      while (curr && curr->next && curr->next != block)
          curr = curr->next;
      if (curr &&
          (char*)curr + sizeof(alloc_t) + curr->size == (char*)block) {
          //kprintf("free: coalescing with previous at %p (size %llu)\n", curr, curr->size);
          curr->size += sizeof(alloc_t) + block->size;
          curr->next = block->next;
      }
  }
}