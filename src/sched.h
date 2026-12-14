/*
 * sched.h - CPU rejalashtirish (scheduling) algoritmlari simulyatori
 * Operatsion tizimlar fani, 4-topshiriq (erkin mavzu, C tili)
 */
#ifndef SCHED_H
#define SCHED_H

#include <stddef.h>

#define MAX_PROCESSES 64
#define MAX_ARRIVAL   100000
#define MAX_BURST     1000

typedef enum {
    ALG_FCFS,
    ALG_SJF,
    ALG_SRTF,
    ALG_PRIORITY,
    ALG_RR,
    ALG_COUNT
} Algorithm;

typedef struct {
    int pid;
    int arrival;
    int burst;
    int priority;
    int remaining;
    int start;
    int finish;
    int waiting;
    int turnaround;
    int response;
} Process;

typedef struct {
    int pid;
    int start;
    int end;
} Slice;

typedef struct {
    Slice *slices;
    size_t n_slices;
    size_t cap;
    int total_time;
    int busy_time;
    double avg_waiting;
    double avg_turnaround;
    double avg_response;
    double cpu_utilization;
    double throughput;
} Result;

const char *alg_name(Algorithm a);
const char *alg_code(Algorithm a);
int alg_from_string(const char *s, Algorithm *out);
int simulate(Algorithm alg, const Process *in, int n, int quantum,
             Process *out, Result *res);
void result_free(Result *res);

#endif
