#include <barelib.h>
#include <thread.h>
#include <interrupts.h>

uint32 current_thread = 0;

static void trampoline(void) {
  asm volatile("sret");
}

thread_t thread_table[NTHREADS];  /*  Create a table of threads (one extra for the idle thread)  */

/*  Creates a new thread and adds it to the thread table  */
int32 create_thread(void* proc, char* arg, uint32 arglen) {
    /* Find a free thread slot with timeout */
    for (uint32 i = 0; i < NTHREADS; i++) {
        if (thread_table[i].state == TH_FREE) {
            /* Initialize thread state */
            thread_table[i].state = TH_RUNNABLE;
            thread_table[i].parent = current_thread;
            thread_table[i].retval = 0;
            thread_table[i].priority = 0;
            
            /* Set up stack pointer */
            thread_table[i].stackptr = (uint64*)get_stack(i);
            
            /* Initialize stack for context switching */
            uint64* stack = thread_table[i].stackptr;
            *--stack = (uint64)trampoline;  /* Return address */
            *--stack = (uint64)proc;        /* Function pointer */
            *--stack = (uint64)arg;         /* Argument */
            thread_table[i].stackptr = stack;
            
            return i;  /* Return thread ID */
        }
    }
    return -1;  /* No free thread slots available */
}
