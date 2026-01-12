#include <barelib.h>
#include <queue.h>
#include <thread.h>
#include <sleep.h>
#include <syscall.h>
#include <interrupts.h>

queue_t sleep_list;

/*  Places the thread into a sleep state and inserts it into the  *
 *  sleep delta list.                                             */
int32 sleep_thread(uint32 threadid, uint32 delay) 
{
  if (threadid >= NTHREADS || thread_table[threadid].state == TH_FREE || thread_table[threadid].state == TH_SLEEP)
  {
    return -1;
  }
  if (thread_table[threadid].state == TH_READY)
  {
    
    queue_t* current = ready_list.qnext;

    
    while (current != &ready_list)
    {
      uint32 current_id = current - queue_table;
      if (current_id == threadid)
      {
        if (current->qprev)
         current->qprev->qnext = current->qnext;
        if (current->qnext)
         current->qnext->qprev = current->qprev;

        if (ready_list.qnext == current)
         ready_list.qnext = current->qnext;
        if (ready_list.qprev == current)
         ready_list.qprev = current->qprev;
        
        if (ready_list.qnext == &ready_list || ready_list.qnext == NULL) 
        {
          ready_list.qnext = NULL;
          ready_list.qprev = NULL;
        }
        current->qnext = NULL;
        current->qprev = NULL;

        break;
      }
      current = current->qnext;
    }
  }

  thread_table[threadid].state = TH_SLEEP;
  queue_t* new = &queue_table[threadid];
  new->key = delay;

  queue_t* current = sleep_list.qnext;
  queue_t* prev = &sleep_list;

  while (current != NULL && current != &sleep_list && delay >= current->key) 
  {
      delay -= current->key;
      prev = current;
      current = current->qnext;
  }
  new->key = delay;

  if (current != NULL && current != &sleep_list) 
  {
    current->key -= delay;
  }

  new->qnext = current;
  new->qprev = prev;
  prev->qnext = new;

  if (current) 
  {
    current->qprev = new;
  } 
  else 
  {
    sleep_list.qprev = new;
  }

  raise_syscall(RESCHED);
  
  return 0;

}

/*  If the thread is in the sleep state, remove the thread from the  *
 *  sleep queue and resumes it.                                      */
int32 unsleep_thread(uint32 threadid) 
{
  if (thread_table[threadid].state != TH_SLEEP)
  {
    return -1;
  }
  queue_t* current = sleep_list.qnext;

  while (current != &sleep_list)
  {
    uint32 current_id = current - queue_table;
    if (current_id == threadid)
    {
      if (current->qnext && current->qnext != &sleep_list) 
      {
        current->qnext->key += current->key;
      } 
      if (current->qprev) 
      {
        current->qprev->qnext = current->qnext;
      }
      if (current->qnext)
      {
        current->qnext->qprev = current->qprev;
      }
      if (sleep_list.qnext == current)
      {
        sleep_list.qnext = current->qnext;
      }
      if (sleep_list.qprev == current)
      {
       sleep_list.qprev = current->qprev;
      }
      if (sleep_list.qnext == &sleep_list || sleep_list.qnext == NULL) 
      {
        sleep_list.qnext = NULL;
        sleep_list.qprev = NULL;
      }

      current->qnext = NULL;
      current->qprev = NULL;
      break;
    }
    current = current->qnext;
  }
  thread_table[threadid].state = TH_READY;
  enqueue_thread(&ready_list, threadid);
  raise_syscall(RESCHED);
  

  return 0;
}