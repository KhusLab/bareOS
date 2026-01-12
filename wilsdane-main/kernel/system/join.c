#include <barelib.h>
#include <thread.h>
#include <interrupts.h>
#include <syscall.h>
#include <bareio.h>

/*
 * Takes an index into the thread_table. 
 * If the thread is TH_DEFUNCT, mark it TH_FREE and return retval.
 * Otherwise, block the current thread on the target thread's semaphore.
 */
int32 join_thread(uint32 threadid) 
{
    if (threadid >= NTHREADS || thread_table[threadid].state == TH_FREE) {
        return -1;
    }

    if (thread_table[threadid].parent != current_thread) {
        return -1;
    }

    // Wait on the target thread's semaphore
    wait_sem(&thread_table[threadid].sem);

    int retval = thread_table[threadid].retval;
    thread_table[threadid].state = TH_FREE;
    return retval;
}
