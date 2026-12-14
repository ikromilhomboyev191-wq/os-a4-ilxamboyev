#include <math.h>
#include <stdio.h>

#include "../src/sched.h"

static int checks = 0, failed = 0;

#define CHECK_NEAR(name, got, want) do { \
    checks++; \
    if (fabs((got) - (want)) > 1e-9) { \
        failed++; \
        printf(" XATO: %s: kutilgan %.4f, olingan %.4f\n", \
               name, (double)(want), (double)(got)); \
    } \
} while (0)

#define CHECK_INT(name, got, want) do { \
    checks++; \
    if ((got) != (want)) { \
        failed++; \
        printf(" XATO: %s: kutilgan %d, olingan %d\n", \
               name, (int)(want), (int)(got)); \
    } \
} while (0)

static const Process SET[4] = {
    { 1, 0, 8, 2, 0, 0, 0, 0, 0, 0 },
    { 2, 1, 4, 3, 0, 0, 0, 0, 0, 0 },
    { 3, 2, 9, 1, 0, 0, 0, 0, 0, 0 },
    { 4, 3, 5, 4, 0, 0, 0, 0, 0, 0 },
};

static void run(const char *label, Algorithm alg, int q,
                double wait, double tat, double resp)
{
    Process out[4];
    Result r;
    printf("[test] %s\n", label);
    checks++;
    if (simulate(alg, SET, 4, q, out, &r) < 0) {
        failed++;
        printf(" XATO: simulate() -1 qaytardi\n");
        return;
    }
    CHECK_NEAR("o'rtacha kutish", r.avg_waiting, wait);
    CHECK_NEAR("o'rtacha aylanish", r.avg_turnaround, tat);
    CHECK_NEAR("o'rtacha javob", r.avg_response, resp);
    CHECK_INT("jami vaqt", r.total_time, 26);
    CHECK_NEAR("CPU bandligi", r.cpu_utilization, 100.0);
    result_free(&r);
}

static void test_finish_times(void)
{
    Process out[4];
    Result r;
    printf("[test] SRTF: tugash vaqtlari\n");
    simulate(ALG_SRTF, SET, 4, 0, out, &r);
    CHECK_INT("P1 tugadi", out[0].finish, 17);
    CHECK_INT("P2 tugadi", out[1].finish, 5);
    CHECK_INT("P3 tugadi", out[2].finish, 26);
    CHECK_INT("P4 tugadi", out[3].finish, 10);
    result_free(&r);
}

static void test_idle(void)
{
    Process in[1] = { { 7, 2, 3, 1, 0, 0, 0, 0, 0, 0 } }, out[1];
    Result r;
    printf("[test] bekor (idle) vaqt: jarayon 2-vaqtda keladi\n");
    CHECK_INT("simulate", simulate(ALG_FCFS, in, 1, 0, out, &r), 0);
    CHECK_INT("jami vaqt", r.total_time, 5);
    CHECK_NEAR("CPU bandligi", r.cpu_utilization, 60.0);
    CHECK_INT("bo'laklar soni", (int)r.n_slices, 2);
    CHECK_INT("1-bo'lak idle", r.slices[0].pid, -1);
    CHECK_INT("2-bo'lak P7", r.slices[1].pid, 7);
    result_free(&r);
}

static void test_invalid(void)
{
    Process bad[1] = { { 1, 0, 0, 1, 0, 0, 0, 0, 0, 0 } }, out[1];
    Result r;
    printf("[test] noto'g'ri kirishlar rad etiladi\n");
    CHECK_INT("burst = 0", simulate(ALG_FCFS, bad, 1, 0, out, &r), -1);
    CHECK_INT("n = 0", simulate(ALG_FCFS, SET, 0, 0, out, &r), -1);
    Process out4[4];
    CHECK_INT("RR kvant = 0", simulate(ALG_RR, SET, 4, 0, out4, &r), -1);
}

int main(void)
{
    run("FCFS", ALG_FCFS, 0, 8.75, 15.25, 8.75);
    run("SJF (preemptive emas)", ALG_SJF, 0, 7.75, 14.25, 7.75);
    run("SRTF", ALG_SRTF, 0, 6.5, 13.0, 4.25);
    run("Priority", ALG_PRIORITY, 0, 10.0, 16.5, 10.0);
    run("Round Robin, kvant = 3", ALG_RR, 3, 13.5, 20.0, 3.0);
    test_finish_times();
    test_idle();
    test_invalid();

    printf("\nTekshiruvlar: %d, muvaffaqiyatsiz: %d\n", checks, failed);
    return failed ? 1 : 0;
}
