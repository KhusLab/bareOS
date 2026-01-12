#include <barelib.h>
#include <shell.h>
#include <thread.h>
#include <bareio.h>
#include <syscall.h>

void initialize(void);
void display_kernel_info(void);

extern byte shell(char* arg);

/*
 *  This file contains the C code entry point executed by the kernel.
 *  It is called by the bootstrap sequence once the hardware is configured.
 *      (see bootstrap.s)
 */

static void root_thread(void) {
  /* Post-boot student code goes here */
  /*First task performed by operating system, runs independently as an infitne loop*/
  /*calls/creates the shell, allows user access to system*/
  /*Modify this to call shell in infinite loop*/
  /* -------------------------------- */
  
  init_threads();
  kprintf("Initialized threads\n");
  uint32 shell_thread = create_thread((void*)shell, NULL, 0);
  kprintf("Created shell thread\n");
  kprintf("Shell thread is %d\n", shell_thread);
  
  resume_thread(shell_thread);
  
  while (1) {
    raise_syscall(RESCHED);
  }

  /* -------------------------------- */
  
}

/*
 *  First c function called
 *  Used to initialize devices before starting steady state behavior
 */
void supervisor_start(void) {
  initialize();
  display_kernel_info();
  root_thread();
}
