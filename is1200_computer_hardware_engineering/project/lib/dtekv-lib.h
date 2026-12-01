// External source: Vendored from course resources
#ifndef DTEKV_LIB_H
#define DTEKV_LIB_H
#include <stdint.h>

void printc(char s);
void print(char *s);
void print_dec(uint32_t x);
void print_hex32(uint32_t x);
void handle_exception(
    uint32_t arg0,
    uint32_t arg1,
    uint32_t arg2,
    uint32_t arg3,
    uint32_t arg4,
    uint32_t arg5,
    uint32_t mcause,
    uint32_t syscall_num
);
int32_t nextprime(int32_t inval);

#endif
