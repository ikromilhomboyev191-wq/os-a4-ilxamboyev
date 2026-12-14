#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sched.h"

static const Process SAMPLE[] = {
    { 1, 0, 8, 2, 0, 0, 0, 0, 0, 0 },
    { 2, 1, 4, 3, 0, 0, 0, 0, 0, 0 },
    { 3, 2, 9, 1, 0, 0, 0, 0, 0, 0 },
    { 4, 3, 5, 4, 0, 0, 0, 0, 0, 0 },
};

static void usage(const char *prog)
{
    printf("CPU rejalashtirish simulyatori\n\n"
           "Foydalanish: %s [-a ALG] [-q KVANT] [-s] [fayl]\n\n"
           " -a ALG     algoritm: fcfs | sjf | srtf | prio | rr | all (standart: all)\n"
           " -q KVANT  Round Robin vaqt kvanti, butun son >= 1 (standart: 4)\n"
           " -s         faqat umumiy taqqoslash jadvalini chiqarish\n"
           " -h         shu yordam xabari\n"
           " fayl       jarayonlar fayli; berilmasa, namunaviy data ishlatiladi\n",
           prog);
}

static int load_processes(const char *path, Process *p, int max)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "Xato: '%s' faylini ochib bo'lmadi\n", path);
        return -1;
    }

    char line[256];
    int n = 0, lineno = 0;
    while (fgets(line, sizeof line, f)) {
        lineno++;
        char *s = line;
        while (isspace((unsigned char)*s)) s++;
        if (*s == '#' || *s == '\0') continue;

        int pid, arrival, burst, prio = 1;
        int got = sscanf(s, "%d %d %d %d", &pid, &arrival, &burst, &prio);
        if (got < 3) {
            fprintf(stderr,
                    "Xato: %s:%d qator noto'g'ri (kutilgan: PID KELISH VAQT [USTUVORLIK])\n",
                    path, lineno);
            fclose(f);
            return -1;
        }
        if (n >= max) {
            fprintf(stderr, "Xato: jarayonlar soni %d dan oshmasligi kerak\n", max);
            fclose(f);
            return -1;
        }
        for (int i = 0; i < n; i++) {
            if (p[i].pid == pid) {
                fprintf(stderr, "Xato: %s:%d PID %d takrorlangan\n", path, lineno, pid);
                fclose(f);
                return -1;
            }
        }
        if (arrival < 0 || arrival > MAX_ARRIVAL ||
            burst < 1 || burst > MAX_BURST) {
            fprintf(stderr,
                    "Xato: %s:%d kelish vaqti 0..%d, bajarilish vaqti 1..%d bo'lishi kerak\n",
                    path, lineno, MAX_ARRIVAL, MAX_BURST);
            fclose(f);
            return -1;
        }
        memset(&p[n], 0, sizeof p[n]);
        p[n].pid = pid;
        p[n].arrival = arrival;
        p[n].burst = burst;
        p[n].priority = prio;
        n++;
    }
    fclose(f);
    if (n == 0) {
        fprintf(stderr, "Xato: '%s' faylida jarayon topilmadi\n", path);
        return -1;
    }
    return n;
}

static int digits(int v)
{
    int d = 1;
    while (v >= 10) {
        v /= 10;
        d++;
    }
    return d;
}

static void print_gantt(const Result *r)
{
    const int LIMIT = 76;
    size_t i = 0;
    while (i < r->n_slices) {
        char top[512] = "", bot[512] = "";
        int len = 0;
        size_t j = i;
        for (; j < r->n_slices; j++) {
            const Slice *s = &r->slices[j];
            char label[16];
            if (s->pid < 0) snprintf(label, sizeof label, "idle");
            else snprintf(label, sizeof label, "P%d", s->pid);
            int dur = s->end - s->start;
            int w = (int)strlen(label) + 2;
            if (w < digits(s->end) + 2) w = digits(s->end) + 2;
            if (w < dur + 1) w = dur + 1 > 12 ? 12 : dur + 1;
            if (len + w + 1 > LIMIT && j > i) break;

            int pad = w - (int)strlen(label);
            int left = pad / 2, right = pad - left;
            char cell[64], tm[32];
            snprintf(cell, sizeof cell, "|%*s%s%*s", left, "", label, right, "");
            snprintf(tm, sizeof tm, "%-*d", w + 1, s->start);
            strcat(top, cell);
            strcat(bot, tm);
            len += w + 1;
        }
        strcat(top, "|");
        char tail[16];
        snprintf(tail, sizeof tail, "%d", r->slices[j - 1].end);
        strcat(bot, tail);
        printf(" %s\n %s\n", top, bot);
        i = j;
    }
}

static void print_one(Algorithm alg, const Process *p, int n,
                      const Result *r, int quantum)
{
    printf("\n=== %s", alg_name(alg));
    if (alg == ALG_RR) printf(", kvant = %d", quantum);
    printf(" ===\n\n");

    printf(" %-5s %-8s %-6s %-6s %-8s %-11s %-8s %-8s\n",
           "PID", "Kelish", "Vaqt", "Ustuv", "Tugadi",
           "Aylanish", "Kutish", "Javob");
    for (int i = 0; i < n; i++) {
        printf(" P%-4d %-8d %-6d %-6d %-8d %-11d %-8d %-8d\n",
               p[i].pid, p[i].arrival, p[i].burst, p[i].priority,
               p[i].finish, p[i].turnaround, p[i].waiting, p[i].response);
    }

    printf("\n Gantt diagrammasi:\n");
    print_gantt(r);
    printf("\n O'rtacha kutish vaqti     : %.2f\n"
           " O'rtacha aylanish vaqti : %.2f\n"
           " O'rtacha javob vaqti      : %.2f\n"
           " CPU bandligi              : %.1f %%\n"
           " O'tkazuvchanlik           : %.3f jarayon/vaqt birligi\n",
           r->avg_waiting, r->avg_turnaround, r->avg_response,
           r->cpu_utilization, r->throughput);
}

int main(int argc, char **argv)
{
    const char *path = NULL;
    int quantum = 4, summary_only = 0, all = 1;
    Algorithm chosen = ALG_FCFS;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-s") == 0) {
            summary_only = 1;
        } else if (strcmp(argv[i], "-a") == 0 && i + 1 < argc) {
            const char *v = argv[++i];
            if (strcmp(v, "all") == 0) all = 1;
            else if (alg_from_string(v, &chosen) == 0) all = 0;
            else {
                fprintf(stderr, "Xato: noma'lum algoritm '%s'\n", v);
                return 2;
            }
        } else if (strcmp(argv[i], "-q") == 0 && i + 1 < argc) {
            char *end;
            long q = strtol(argv[++i], &end, 10);
            if (*end != '\0' || q < 1 || q > MAX_BURST) {
                fprintf(stderr,
                        "Xato: kvant 1..%d oralig'idagi butun son bo'lishi kerak\n",
                        MAX_BURST);
                return 2;
            }
            quantum = (int)q;
        } else if (argv[i][0] == '-') {
            fprintf(stderr,
                    "Xato: noma'lum parametr '%s' (yordam: -h)\n",
                    argv[i]);
            return 2;
        } else {
            path = argv[i];
        }
    }

    Process input[MAX_PROCESSES], out[MAX_PROCESSES];
    int n;
    if (path) {
        n = load_processes(path, input, MAX_PROCESSES);
        if (n < 0) return 1;
    } else {
        n = (int)(sizeof SAMPLE / sizeof SAMPLE[0]);
        memcpy(input, SAMPLE, sizeof SAMPLE);
        printf("(fayl berilmadi: namunaviy 4 ta jarayon ishlatilmoqda)\n");
    }

    printf("Kirish ma'lumotlari: %d ta jarayon\n", n);
    printf(" %-5s %-8s %-6s %-6s\n", "PID", "Kelish", "Vaqt", "Ustuv");
    for (int i = 0; i < n; i++)
        printf(" P%-4d %-8d %-6d %-6d\n",
               input[i].pid, input[i].arrival, input[i].burst, input[i].priority);

    int first = all ? 0 : (int)chosen;
    int last = all ? ALG_COUNT - 1 : (int)chosen;
    double aw[ALG_COUNT], at[ALG_COUNT], ar[ALG_COUNT], cu[ALG_COUNT];

    for (int a = first; a <= last; a++) {
        Result res;
        if (simulate((Algorithm)a, input, n, quantum, out, &res) < 0) {
            fprintf(stderr, "Xato: simulyatsiya bajarilmadi\n");
            return 1;
        }
        if (!summary_only)
            print_one((Algorithm)a, out, n, &res, quantum);
        aw[a] = res.avg_waiting;
        at[a] = res.avg_turnaround;
        ar[a] = res.avg_response;
        cu[a] = res.cpu_utilization;
        result_free(&res);
    }

    if (all) {
        int best = 0;
        for (int a = 1; a < ALG_COUNT; a++)
            if (aw[a] < aw[best]) best = a;
        printf("\n=== Taqqoslash (RR kvanti = %d) ===\n\n", quantum);
        printf(" %-38s %-10s %-10s %-10s %-8s\n",
               "Algoritm", "Kutish", "Aylanish", "Javob", "CPU %");
        for (int a = 0; a < ALG_COUNT; a++)
            printf(" %-38s %-10.2f %-10.2f %-10.2f %-8.1f%s\n",
                   alg_name((Algorithm)a), aw[a], at[a], ar[a], cu[a],
                   a == best ? " <- eng kam kutish" : "");
    }
    return 0;
}
