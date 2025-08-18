#include <stdarg.h>
#include <stddef.h>
#define SERIAL_OUT 0x16969
#define EXIT       0x17000
static void exit(char code) {
    *((char*)EXIT) = code;
}

void _start()  __attribute__((section(".entry")));
void _start() {
    exit(69);
    for(;;);
}
