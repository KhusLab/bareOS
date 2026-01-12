#include <bareio.h>
#include <barelib.h>


void kprintf(const char *template, ...) {
    va_list args;
    va_start(args, template);

    for (int i = 0; template[i] != '\0'; i++) {
        char c = template[i];
        if (c != '%') {
            uart_putc(c);
        } else {
            char nextChar = template[i + 1];
            switch (nextChar) {
                case '%':
                    uart_putc(nextChar);
                    break;
                case 'd': {
                    uint64 number = va_arg(args, uint64);
                    uint64 biggest10 = 1;
                    while (number / biggest10 >= 10) { // Find the largest power of 10
                        biggest10 *= 10;
                    }
                    while (biggest10 > 0) {
                        char toOutput = (char)(number / biggest10) + '0';
                        uart_putc(toOutput);
                        number %= biggest10;
                        biggest10 /= 10;
                    }
                    break;
                }
                case 'x': {
                    uint64 hexNumber = va_arg(args, uint64);
                    uint64 biggest16 = 1;
                    while (hexNumber / biggest16 >= 16) { // Find the largest power of 16
                        biggest16 *= 16;
                    }

                    uart_putc('0');
                    uart_putc('x');

                    while (biggest16 > 0) {
                        char toOutput = (char)(hexNumber / biggest16);
                        if (toOutput <= 9)
                            toOutput += '0';
                        else
                            toOutput += 'a' - 10;
                        uart_putc(toOutput);
                        hexNumber %= biggest16;
                        biggest16 /= 16;
                    }
                    break;
                }
                case 's': {
                    char* string = va_arg(args, char*);
                    for (int i = 0; string[i] != '\0'; i++) {
                        uart_putc(string[i]);
                    }
                    break;
                }
                case 'c': {
                    uart_putc((char)va_arg(args, int));
                    break;
                }
            }
            i++; 
        }
    }

    va_end(args);
}
