#include <barelib.h>
#include <bareio.h> 
#include <queue.h> 
#include <thread.h>

extern queue_t ready_list;

extern uint32 current_thread;  /* ID of currently running thread */

/*
 *  'init_threads' sets up the thread table so that each thread is
 *  ready to be started.  It also sets  the init  thread (running
 *  the 'start' function) to be  running as the  current  thread.
 */
void init_threads(void) {
  for (int i=0; i<NTHREADS; i++) {
    thread_table[i].state = TH_FREE; // initial to free
    //kprintf("Initializing thread %d with state %d\n", i, thread_table[i].state); // debug
    // Only enqueue when transitioning to runnable state later
    thread_table[i].parent = NTHREADS;
    thread_table[i].priority = 0;
    thread_table[i].stackptr = (uint64*)get_stack(i);
  }
  current_thread = 0;
  thread_table[current_thread].state = TH_RUNNING; 
  thread_table[current_thread].priority = (uint32)-1;
}
