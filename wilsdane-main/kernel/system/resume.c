#include <barelib.h>
#include <interrupts.h>
#include <syscall.h>
#include <thread.h>
#include <queue.h>
#include <bareio.h> 

void add_to_ready_list(uint32 threadid) {
    /* Validate thread state */
    if (threadid >= NTHREADS || 
        thread_table[threadid].state == TH_FREE || 
        thread_table[threadid].state == TH_RUNNING) {
        //kprintf("Error: Invalid thread state for ready list\n");
        return;
    }
    
    /* Set thread state to ready */
    thread_table[threadid].state = TH_READY;
    
    /* Add thread to ready queue using enqueue_thread */
    if (enqueue_thread(&ready_list, threadid) == -1) {
        //kprintf("Error: Failed to enqueue thread %d\n", threadid);
    }
}

/*  Takes a index into the thread table of a thread to resume.  If the thread is already  *
 *  ready  or running,  returns an error.  Otherwise, adds the thread to the ready list,  *
 *  sets  the thread's  state to  ready and raises a RESCHED  syscall to  schedule a new  *
 *  thread.  Returns the threadid to confirm resumption.                                  */
int32 resume_thread(uint32 threadid) {
    //kprintf("Attempting to resume thread %d\n", threadid); // Debugging statement
    // Check if the thread ID is valid with timeout
    
    if (threadid >= NTHREADS || thread_table[threadid].state == TH_FREE || thread_table[threadid].state == TH_RUNNING) {
        return -1; // Invalid thread
    }

    // Check if the thread is already running or in a defunct state
    if (thread_table[threadid].state == TH_RUNNING || thread_table[threadid].state == TH_DEFUNCT) {
        return -1; // Cannot resume
    }
    
    // Set the thread's state to TH_READY if it was not already
    if (thread_table[threadid].state != TH_READY) {
        thread_table[threadid].state = TH_READY;
    }

    // Add the thread to the ready list
    add_to_ready_list(threadid);

    // Raise the RESCHED syscall to switch to a different thread
    //kprintf("Raising RESCHED syscall for thread %d\n", threadid); // Debugging statement
    raise_syscall(RESCHED);

    return threadid; 
}