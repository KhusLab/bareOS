/*
 *  This file contains functions for initializing and handling interrupts
 *  from the hardware timer.
 */

 #include <barelib.h>
 #include <interrupts.h>
 #include <syscall.h>
 #include <bareio.h>
 #include <thread.h>
 #include <queue.h>
 #include <sleep.h>
 
 #define TRAP_TIMER_ENABLE 0xa0
 
 volatile uint32* clint_timer_addr  = (uint32*)0x2004000;
 const uint32 timer_interval = 100000;
 
 /*
  * This function is called as part of the bootstrapping sequence
  * to enable the timer. (see bootstrap.s)
  */
 void init_clk(void) {
     *clint_timer_addr = timer_interval;
     set_interrupt(TRAP_TIMER_ENABLE);
 }
 
 /* 
  * This function is triggered every 'timer_interval' microseconds 
  * automatically.  (see '__traps' in bootstrap.s)
  */
 s_interrupt handle_clk(void) {
     acknowledge_interrupt();
     /* Student timer code goes here */
     /* ---------------------------- */
     queue_t* head = sleep_list.qnext;
 
     // If the list is empty, just reschedule once and return
    if (head != &sleep_list && head->key > 0) {
        if (head->key > 10)
            head->key -= 10;
        else
            head->key = 0;
    }
 
     // Wake up all threads at front of the list whose key is 0
     while (sleep_list.qnext != &sleep_list && sleep_list.qnext->key == 0) {
         uint32 threadid = 0;
         for (int i = 0; i < NTHREADS; i++) {
             if (&queue_table[i] == sleep_list.qnext) {
                 threadid = i;
                 break;
             }
         }
         unsleep_thread(threadid); // Moves it to ready list and unlinks from sleep list
     }

     raise_syscall(RESCHED);
     /* ---------------------------- */
 } 