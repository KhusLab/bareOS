#include <bareio.h>
#include <barelib.h>

byte builtin_echo(char* input) 
{
  int totalCharsRead = 0;
  char* message = input + 5;

  if (message != NULL && message[0] != '\0')
  {
    while (*message)
    {
      uart_putc(*message++);
    }
    uart_putc('\n');
    return 0;
  }

  char buffer[1024];
  int length;

  while(1) //looping through until line empty
  {
    char character;
    length = 0;

    while (((character = uart_getc()) != '\n') && length < 1023) 
    {
      buffer[length++] = character;
      totalCharsRead++;
    }
    
    buffer[length] = '\0';
  
    if (length == 0) 
    {
      return totalCharsRead;
    }

    for (int i = 0; i < length; i++)
    {
      uart_putc(buffer[i]);
    }
    uart_putc('\n');
  }
  return 1;
}
