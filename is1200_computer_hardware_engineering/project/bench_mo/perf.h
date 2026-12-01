#ifndef PERF_H
#define PERF_H

typedef struct {
    unsigned int mcycle;
    unsigned int minstret;
    unsigned int mhpmcounter3;
    unsigned int mhpmcounter4;
    unsigned int mhpmcounter5;
    unsigned int mhpmcounter6;
    unsigned int mhpmcounter7;
    unsigned int mhpmcounter8;
    unsigned int mhpmcounter9;
} perf_counters;

extern void clear_counters(void);
extern void read_counters(perf_counters *counters);
extern int read_test();

void perf_clear(void){
    clear_counters();
}

void perf_read(perf_counters *counters){
    read_counters(counters);
}

#endif