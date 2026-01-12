#include <thread.h>
#include <queue.h>
#include <bareio.h>
#include <barelib.h>
#include <syscall.h>
#include <sleep.h>

/*  Queues entries in bareOS are contained in the 'queue_table' array.  Each queue has a "root"
 *  that contains  pointers to  the first  and last  elements in that respective queue.  These
 *  roots are created separately - for example, the 'ready_list', which represents all threads
 *  currently available for scheduling.  Non-root nodes are stored in the 'queue_table' proper.
 *  Each node points to the previous and next node.  */

queue_t queue_table[NTHREADS];   /*  Array of queue elements          */
queue_t ready_list;              /*  Struct with the ready_list root  */

/* 'init_queues' sets all entries in the queue_table to initial values so they   *
 *  can be used safely later during OS operations.                               */
void init_queues(void) {
  for (int i = 0; i < NTHREADS; i++) {
    thread_table[i].state = TH_FREE;
    thread_table[i].stackptr = NULL;
    thread_table[i].parent = 0;
    thread_table[i].retval = 0;
    thread_table[i].priority = 0;

    thread_table[i].sem = create_sem(0);
    thread_table[i].sem.queue.qnext = &thread_table[i].sem.queue;
    thread_table[i].sem.queue.qprev = &thread_table[i].sem.queue;
  }
}



/*  'thread_enqueue' takes a  pointer to the "root" of a queue  and a threadid of a thread  *
 *  to add to the queue.   The thread  will be placed in the queue so that the `key` field  * 
 *  of each  queue entry is in ascending order from head to tail  and FIFO order when keys  *
 *  match.                                                                                  */
int32 enqueue_thread(queue_t* queue, uint32 threadid) 
{
  if (threadid >= NTHREADS || queue_table[threadid].qprev != NULL || queue_table[threadid].qnext != NULL) 
  {
    return -1;
  }
  if (thread_table[threadid].state == TH_FREE || thread_table[threadid].state == TH_DEFUNCT) 
  {
    return -1;
  }

  queue_t* new_entry = &queue_table[threadid];
  new_entry->key = thread_table[threadid].priority;

  queue_t* current = queue->qnext;

  //check for empty queueu
  if (current == NULL) 
  {
    queue->qnext = new_entry;
    queue->qprev = new_entry;
    new_entry->qnext = queue;
    new_entry->qprev = queue;
    return threadid;
  }

  
  while (current != queue && current->key <= new_entry->key) 
  {
    current = current->qnext;
  }


  queue_t* prev = current->qprev;

  new_entry->qnext = current;
  new_entry->qprev = prev;
  prev->qnext = new_entry;
  current->qprev = new_entry;

  if (current == queue->qnext && new_entry->key < current->key) 
  {
    queue->qnext = new_entry;
  }

  if (current == queue) 
  {
    queue->qprev = new_entry;
  }

  return threadid;
}


/*  'thread_dequeue' takes a queue pointer associated with a queue "root" and removes the  *
 *  thread at the head of the queue and returns its the thread table index, ensuring that  *
 *  the queue  maintains its  structure and the head correctly points to the  next thread  *
 *  (if any).                                                                              */
int32 dequeue_thread(queue_t* queue) 
{
  if (queue->qnext == queue) {
    return -1;
  }
  

  queue_t* head = queue->qnext; 
  uint32 threadid = head - queue_table;

  queue->qnext = head->qnext;

  if (queue->qnext != NULL) 
  {
    queue->qnext->qprev = queue;
  } 
  else 
  {
    queue->qprev = NULL;
  }
  if (queue->qprev == queue) 
  {
    queue->qprev = NULL;
    queue->qnext = NULL;
  }

  head->qnext = NULL;
  head->qprev = NULL;
  return threadid;

}