#include "bench.h"

#include "../lib/dtekv-lib.h"

void bench_csv_header(void) {
    print(
        "benchmark,size,"
        "cycles,instret,mem_instr,icache_miss,"
        "dcache_miss,icache_stall,dcache_stall,"
        "hazard_stall,alu_stall\n"
    );
}

void bench_csv_row(
    const char *label,
    const char *size_desc,
    const bench_counters_s *c
) {
    print((char *)label);
    printc(',');
    print((char *)size_desc);
    printc(',');

    print_dec(c->cycle);
    printc(',');
    print_dec(c->instret);
    printc(',');
    print_dec(c->mem_instr);
    printc(',');
    print_dec(c->icache_miss);
    printc(',');
    print_dec(c->dcache_miss);
    printc(',');
    print_dec(c->icache_stall);
    printc(',');
    print_dec(c->dcache_stall);
    printc(',');
    print_dec(c->hazard_stall);
    printc(',');
    print_dec(c->alu_stall);
    printc('\n');
}
