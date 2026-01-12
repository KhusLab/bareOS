#include <barelib.h>
#include "../include/semaphore.h"
#include <interrupts.h>
#include <tty.h>

ring_buffer_t tty_in;
ring_buffer_t tty_out;

semaphore_t in_items;
semaphore_t out_slots;
semaphore_t in_lock;
semaphore_t out_lock;

/*  Initialize the `tty_in_sem` and `tty_out_sem` semaphores  *
 *  for later TTY calls.                                      */
void init_tty(void) {
  in_items   = create_sem(0);
  out_slots  = create_sem(TTY_BUFFLEN);
  in_lock    = create_sem(1);
  out_lock   = create_sem(1);

  tty_in.head = 0;
  tty_in.count = 0;
  tty_in.sem = create_sem(0);              

  tty_out.head = 0;
  tty_out.count = 0;
  tty_out.sem = create_sem(TTY_BUFFLEN);   
}

/*  Get a character  from the `tty_in`  buffer and remove  *
 *  it from the circular buffer.  If the buffer is empty,  * 
 *  wait on  the semaphore  for data to be  placed in the  *
 *  buffer by the UART.                                    */
char tty_getc(void) {
  wait_sem(&tty_in.sem);    

  char ch = tty_in.buffer[tty_in.head];
  tty_in.head = (tty_in.head + 1) % TTY_BUFFLEN;
  tty_in.count--;

  post_sem(&in_lock);

  return ch;
}

/*  Place a character into the `tty_out` buffer and enable  *
 *  uart interrupts.   If the buffer is  full, wait on the  *
 *  semaphore  until notified  that there  space has  been  *
 *  made in the  buffer by the UART. */
void tty_putc(char ch) {
  wait_sem(&tty_out.sem);            

  uint32 tail = (tty_out.head + tty_out.count) % TTY_BUFFLEN;
  tty_out.buffer[tail] = ch;
  tty_out.count++;

  post_sem(&out_lock);        
  set_uart_interrupt(1);      
}