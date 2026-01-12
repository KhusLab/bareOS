#include <bareio.h>
#include <barelib.h>

int strlen(char *string)
{
  int length = 0;
  while (*string)
  {
    length++;
    string++;
  }
  return length;
}

/*
 * 'builtin_hello' prints "Hello, <text>!\n" where <text> is the contents 
 * following "builtin_hello " in the argument and returns 0.  
 * If no text exists, print and error and return 1 instead.
 */
byte builtin_hello(char* arg) 
{
  char *pointer = arg + 6;

  if (arg == NULL || arg[6] == '\0')
  {
    char* error_msg = "Error - bad argument\n";
    while(*error_msg)
    {
      uart_putc(*error_msg++);
    }
    return 1;
  }
  else
  {
    char* msg = "Hello, ";
    while (*msg)
    {
      uart_putc(*msg++);
    }

    while(*pointer)
    {
      uart_putc(*pointer++);
    }
    uart_putc('!');
    uart_putc('\n');

    return 0;
  } 
}
