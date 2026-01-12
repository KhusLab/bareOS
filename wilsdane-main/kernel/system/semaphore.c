#include <interrupts.h>
#include <queue.h>
#include "../include/semaphore.h"
#include <thread.h>
#include <syscall.h>

byte global_mutex = 0;

semaphore_t create_sem(int32 count) {
  semaphore_t sem;

  sem.state = S_USED;
  sem.queue.key = count;  
  sem.queue.qnext = NULL;
  sem.queue.qprev = NULL;

  return sem;
}

int32 free_sem(semaphore_t* sem) {
  if (sem->state == S_FREE)
    return -1;

  lock_mutex(&global_mutex);

  queue_t* head = sem->queue.qnext;
  while (head != NULL && head != &sem->queue) {
    uint32 tid = dequeue_thread(&sem->queue);
    thread_table[tid].state = TH_READY;
    enqueue_thread(&ready_list, tid);
    head = sem->queue.qnext;
  }

  sem->state = S_FREE;

  release_mutex(&global_mutex);
  resched();
  return 0;
}

int32 wait_sem(semaphore_t* sem) {
  if (sem->state == S_FREE)
    return -1;

  lock_mutex(&global_mutex);

  sem->queue.key--;

  if (sem->queue.key < 0) {
    uint32 tid = current_thread;
    thread_table[tid].state = TH_WAITING;

    // Insert current thread into semaphore queue
    if (sem->queue.qnext == NULL || sem->queue.qprev == NULL) {
      sem->queue.qnext = &sem->queue;
      sem->queue.qprev = &sem->queue;
    }

    queue_t* new_node = &queue_table[tid];
    new_node->qnext = &sem->queue;
    new_node->qprev = sem->queue.qprev;
    sem->queue.qprev->qnext = new_node;
    sem->queue.qprev = new_node;

    release_mutex(&global_mutex);

    // Actually yield control (context switch away)
    resched();  

    // After waking up, the thread is READY again
  } else {
    release_mutex(&global_mutex);
  }

  return 0;
}



int32 post_sem(semaphore_t* sem) {
  if (sem->state == S_FREE)
    return -1;

  lock_mutex(&global_mutex);

  sem->queue.key++;  // Use queue.key as the count
  kprintf("POST_SEM: incremented count = %d\n", sem->queue.key);

  queue_t* head = &sem->queue;

  if (head->qnext != NULL && head->qnext != head) {
    queue_t* to_unblock = head->qnext;

    head->qnext = to_unblock->qnext;
    to_unblock->qnext->qprev = head;

    to_unblock->qnext = NULL;
    to_unblock->qprev = NULL;

    uint32 tid = to_unblock - queue_table;
    thread_table[tid].state = TH_READY;

    ready_list.qnext = &queue_table[tid];
    ready_list.qprev = &queue_table[tid];
    queue_table[tid].qnext = &ready_list;
    queue_table[tid].qprev = &ready_list;

    kprintf("POST_SEM: resumed thread %d, calling resched\n", tid);

    release_mutex(&global_mutex);
    resched();
    return 0;
  }

  release_mutex(&global_mutex);
  return 0;
}
