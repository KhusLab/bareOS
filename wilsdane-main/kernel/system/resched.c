#include <barelib.h>
#include <thread.h>
#include <interrupts.h>
#include <syscall.h>
#include <bareio.h>
#include <queue.h>


/*  'resched' places the current running thread into the ready state  *
 *  and  places it onto  the tail of the  ready queue.  Then it gets  *
 *  the head  of the ready  queue  and sets this  new thread  as the  *
 *  'current_thread'.  Finally,  'resched' uses 'ctxsw' to swap from  *
 *  the old thread to the new thread.                                 */
void resched(void) 
{
    int oldID = current_thread;

    
    int newID = dequeue_thread(&ready_list);
    if (newID == -1) 
    {
        return;
    }
   
    if (thread_table[oldID].state == TH_RUNNING || thread_table[oldID].state == TH_READY) 
    {
        thread_table[oldID].state = TH_READY;
        enqueue_thread(&ready_list, oldID);
    }
    thread_table[newID].state = TH_RUNNING;
    current_thread = newID;
    if (oldID != 0) {
        ctxsw(&thread_table[newID].stackptr, &thread_table[oldID].stackptr);
    }
    
}
