#include <bareio.h>
#include <barelib.h>
#include <thread.h>
#include <syscall.h>

//#define PROMPT "bareOS$ "

extern byte builtin_hello(char* arg);
extern byte builtin_echo(char*arg);

int strcmp(char *string1, char *string2)
{
  int i = 0;
  while (string1[i] != '\0')
  {
    if (string1[i] != string2[i])
    {
      return 0;
    }
    i++;
  }
  return string1[i] == string2[i];

}


/*
 * 'shell' loops forever, prompting the user for input, then calling a function based
 * on the text read in from the user.
 * To do
 * Read-Execute-Print Loop cycle, read input from user, call requested function, loop to do it again
 * 2 runnable functions 'hello' and 'echo'
 * Shell must retain the result of previous function and replace the $? in next command with previius result? (What does this mean)
 */

byte shell(char* arg) 
{
  kprintf("Shell started\n");
  char line[1024];
  
  unsigned char last_return_value = 0;
  
  while(1)
  {
    for (int i = 0; i < 1024; i++)
    {
      line[i] = '\0';
    }
    
   char *prompt = "bareOS$ ";
   while (*prompt)
   {
    uart_putc(*prompt++);
   }
   

   char c;
   int counter = 0;

  //input reader
   while (((c = uart_getc()) != '\n') && counter < 1023)
   {
    line[counter] = c;
    counter++;
   }
   line[counter] = '\0'; 



   if (counter == 0)
   {
    continue;
   }

   for (int j = 0; j < counter; j++)
   {
    if (line[j] == '$' && line[j+1] == '?')
    {
      line[j+1] = '0' + (last_return_value  %10);
      line[j] = '0' + (last_return_value / 10);

      if (last_return_value < 10)
      {
        line[j] = line[j+1];
        line[j+1] = '\0';
        
      }      
    }
   }
   
   char *command = line;
   for (int i = 0; line[i] != '\0' && line[i] != '\n'; i++)
   {
    if (line[i] == ' ')
    {
      command[i] = '\0'; 
      break;
    }
      
   }
   
   if (strcmp(command, "hello") == 1)
   {
    last_return_value = create_thread(builtin_hello, line, counter);
    resume_thread(last_return_value);
    last_return_value = join_thread(last_return_value);
  
   }
   else if(strcmp(command, "echo") == 1)
   {
    last_return_value = create_thread(builtin_echo, line, 1024);
    resume_thread(last_return_value);
    last_return_value = join_thread(last_return_value);
    
   }
   else
   {
    char *unknown = "Unknown command\n";
    while (*unknown)
    {
      uart_putc(*unknown++);
    }
    last_return_value = 1;
   }

  }
  return 0;
}
