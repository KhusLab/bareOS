#include <barelib.h>
#include <interrupts.h>
#include <syscall.h>
#include <thread.h>
#include <bareio.h>
#include <queue.h> // Include for ready_list


/*  Takes a index into the thread table of a thread to suspend.  If the thread is  *
 *  not in the  running or  ready state,  returns an error.   Otherwise, sets the  *
 *  thread's  state  to  suspended  and  raises a  RESCHED  syscall to schedule a  *
 *  different thread.  Returns the threadid to confirm suspension.                 */
int32 suspend_thread(uint32 threadid) 
{
  
  if (thread_table[threadid].state != TH_RUNNING && thread_table[threadid].state != TH_READY)
  {
    return -1;
  }

  // Remove the specific thread from the ready_list
  if (thread_table[threadid].state == TH_READY) {
      // Find and remove the thread from ready_list
      queue_t* current = ready_list.qnext;
      while (current != &ready_list && (current - queue_table) != threadid) {
          current = current->qnext;
      }
      if (current != &ready_list) {
          // Remove the thread from queue
          current->qprev->qnext = current->qnext;
          current->qnext->qprev = current->qprev;
          current->qnext = NULL;
          current->qprev = NULL;
      }
  }

  thread_table[threadid].state = TH_SUSPEND;
  raise_syscall(RESCHED);
  return threadid;
  
  
}