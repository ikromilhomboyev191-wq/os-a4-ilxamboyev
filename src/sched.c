#include "sched.h"

#include <stdlib.h>
#include <string.h>

static const char *const NAMES[ALG_COUNT] = {
    "FCFS (First Come First Served)",
    "SJF (Shortest Job First)",
    "SRTF (Shortest Remaining Time First)",
    "Priority (preemptive emas)",
    "Round Robin"
};
static const char *const CODES[ALG_COUNT] = {
    "fcfs", "sjf", "srtf", "prio", "rr"
};

const char *alg_name(Algorithm a)
{
    return (a >= 0 && a < ALG_COUNT) ? NAMES[a] : "?";
}

const char *alg_code(Algorithm a)
{
    return (a >= 0 && a < ALG_COUNT) ? CODES[a] : "?";
}

int alg_from_string(const char *s, Algorithm *out)
{
    for (int i = 0; i < ALG_COUNT; i++) {
        if (strcmp(s, CODES[i]) == 0) {
            *out = (Algorithm)i;
            return 0;
        }
    }
    if (strcmp(s, "priority") == 0) {
        *out = ALG_PRIORITY;
        return 0;
    }
    return -1;
}

void result_free(Result *res)
{
    if (!res) return;
    free(res->slices);
    res->slices = NULL;
    res->n_slices = res->cap = 0;
}

static int add_tick(Result *res, int pid, int t)
{
    if (res->n_slices > 0) {
        Slice *last = &res->slices[res->n_slices - 1];
        if (last->pid == pid && last->end == t) {
            last->end = t + 1;
            return 0;
        }
    }
    if (res->n_slices == res->cap) {
        size_t ncap = res->cap ? res->cap * 2 : 64;
        Slice *tmp = realloc(res->slices, ncap * sizeof *tmp);
        if (!tmp) return -1;
        res->slices = tmp;
        res->cap = ncap;
    }
    res->slices[res->n_slices].pid = pid;
    res->slices[res->n_slices].start = t;
    res->slices[res->n_slices].end = t + 1;
    res->n_slices++;
    return 0;
}

static int key1(Algorithm alg, const Process *p)
{
    switch (alg) {
    case ALG_FCFS:     return p->arrival;
    case ALG_SJF:      return p->burst;
    case ALG_SRTF:     return p->remaining;
    case ALG_PRIORITY: return p->priority;
    default:           return 0;
    }
}

static int better(Algorithm alg, const Process *p, int a, int b, int current)
{
    int ka = key1(alg, &p[a]), kb = key1(alg, &p[b]);
    if (ka != kb) return ka < kb;
    if (alg == ALG_SRTF) {
        if (a == current) return 1;
        if (b == current) return 0;
    }
    if (p[a].arrival != p[b].arrival)
        return p[a].arrival < p[b].arrival;
    return a < b;
}

static int validate(const Process *in, int n, Algorithm alg, int quantum)
{
    if (!in || n < 1 || n > MAX_PROCESSES) return -1;
    if (alg < 0 || alg >= ALG_COUNT) return -1;
    if (alg == ALG_RR && quantum < 1) return -1;
    for (int i = 0; i < n; i++) {
        if (in[i].arrival < 0 || in[i].arrival > MAX_ARRIVAL) return -1;
        if (in[i].burst < 1 || in[i].burst > MAX_BURST) return -1;
    }
    return 0;
}

static int run_selective(Algorithm alg, Process *p, int n, Result *res)
{
    int preemptive = (alg == ALG_SRTF);
    int t = 0, done = 0, current = -1;

    while (done < n) {
        int pick = -1;
        if (current != -1 && !preemptive) {
            pick = current;
        } else {
            for (int i = 0; i < n; i++) {
                if (p[i].arrival <= t && p[i].remaining > 0 &&
                    (pick == -1 || better(alg, p, i, pick, current)))
                    pick = i;
            }
        }
        if (pick == -1) {
            if (add_tick(res, -1, t) < 0) return -1;
            t++;
            continue;
        }
        if (p[pick].start < 0) p[pick].start = t;
        p[pick].remaining--;
        if (add_tick(res, p[pick].pid, t) < 0) return -1;
        t++;
        current = pick;
        if (p[pick].remaining == 0) {
            p[pick].finish = t;
            done++;
            current = -1;
        }
    }
    return 0;
}

static int run_round_robin(Process *p, int n, int quantum, Result *res)
{
    int queue[MAX_PROCESSES + 1];
    int head = 0, tail = 0, count = 0;
    int enqueued[MAX_PROCESSES] = { 0 };
    int t = 0, done = 0, running = -1, used = 0, requeue = -1;

    while (done < n) {
        for (int i = 0; i < n; i++) {
            if (!enqueued[i] && p[i].arrival <= t) {
                queue[tail] = i;
                tail = (tail + 1) % (MAX_PROCESSES + 1);
                count++;
                enqueued[i] = 1;
            }
        }
        if (requeue != -1) {
            queue[tail] = requeue;
            tail = (tail + 1) % (MAX_PROCESSES + 1);
            count++;
            requeue = -1;
        }
        if (running == -1 && count > 0) {
            running = queue[head];
            head = (head + 1) % (MAX_PROCESSES + 1);
            count--;
            used = 0;
        }
        if (running == -1) {
            if (add_tick(res, -1, t) < 0) return -1;
            t++;
            continue;
        }
        if (p[running].start < 0) p[running].start = t;
        p[running].remaining--;
        used++;
        if (add_tick(res, p[running].pid, t) < 0) return -1;
        t++;
        if (p[running].remaining == 0) {
            p[running].finish = t;
            done++;
            running = -1;
        } else if (used == quantum) {
            requeue = running;
            running = -1;
        }
    }
    return 0;
}

int simulate(Algorithm alg, const Process *in, int n, int quantum,
             Process *out, Result *res)
{
    if (!out || !res) return -1;
    memset(res, 0, sizeof *res);
    if (validate(in, n, alg, quantum) < 0) return -1;

    for (int i = 0; i < n; i++) {
        out[i] = in[i];
        out[i].remaining = in[i].burst;
        out[i].start = -1;
        out[i].finish = 0;
        out[i].waiting = out[i].turnaround = out[i].response = 0;
    }

    int rc = (alg == ALG_RR)
        ? run_round_robin(out, n, quantum, res)
        : run_selective(alg, out, n, res);
    if (rc < 0) {
        result_free(res);
        return -1;
    }

    double sw = 0, st = 0, sr = 0;
    int last = 0, busy = 0;
    for (int i = 0; i < n; i++) {
        out[i].turnaround = out[i].finish - out[i].arrival;
        out[i].waiting = out[i].turnaround - out[i].burst;
        out[i].response = out[i].start - out[i].arrival;
        sw += out[i].waiting;
        st += out[i].turnaround;
        sr += out[i].response;
        busy += out[i].burst;
        if (out[i].finish > last) last = out[i].finish;
    }
    res->total_time = last;
    res->busy_time = busy;
    res->avg_waiting = sw / n;
    res->avg_turnaround = st / n;
    res->avg_response = sr / n;
    res->cpu_utilization = last > 0 ? 100.0 * busy / last : 0.0;
    res->throughput = last > 0 ? (double)n / last : 0.0;
    return 0;
}
