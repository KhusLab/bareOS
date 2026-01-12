#include <bareio.h>
#include <queue.h> 
#include <barelib.h>
#include <thread.h>
#include <interrupts.h>
#include <syscall.h>

/*
 * Takes an index into the thread_table.
 * If not free, sets it to TH_DEFUNCT and signals its semaphore.
 */
int32 kill_thread(uint32 threadid) {
    if (threadid >= NTHREADS || thread_table[threadid].state == TH_FREE) {
        //kprintf("Attempted to kill invalid or free thread %d\n", threadid);
        return -1;
    }

    //kprintf("Killing thread %d with state %d\n", threadid, thread_table[threadid].state);

    // Mark children threads as free
    for (int i = 0; i < NTHREADS; i++) {
        if (thread_table[i].parent == threadid) {
            thread_table[i].state = TH_FREE;
        }
    }

    // Remove the thread from the ready list
    dequeue_thread(&ready_list);
    thread_table[threadid].state = TH_DEFUNCT;

    // Signal any thread waiting on this thread's semaphore
    post_sem(&thread_table[threadid].sem);

    //kprintf("Thread %d is now defunct\n", threadid);
    raise_syscall(RESCHED);
   //kprintf("Rescheduling after killing thread %d\n", threadid);
    return 0;
}