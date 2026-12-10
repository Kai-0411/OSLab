/*
 * CPU Scheduling Algorithm Simulator
 * Algorithms : FCFS, SJF (non-preemptive), SRTF, Priority (NP & preemptive), Round Robin
 * Features   : Gantt chart, per-process table, WT / TAT / RT averages, comparison table
 * Build      : gcc -Wall -o cpu_scheduler cpu_scheduler.c
 * Priority   : lower number = higher priority
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_P   50
#define MAX_SEG 5000

typedef struct {
    int pid, at, bt, pr;      /* inputs */
    int rem, ct, wt, tat, rt; /* computed */
    int first;                /* first CPU time (-1 = not yet) */
} Proc;

typedef struct { int pid, start, end; } Seg;   /* pid = -1 means CPU idle */

typedef struct {
    char   name[32];
    double awt, atat, art, util;
    int    ctx;
} Result;

enum { FCFS, SJF, SRTF, PRIO_NP, PRIO_P, RR };

static Seg gantt[MAX_SEG];
static int gcount;

/* ---------- Gantt helpers ---------- */
static void add_seg(int pid, int s, int e)
{
    if (e <= s || gcount >= MAX_SEG) return;
    if (gcount > 0 && gantt[gcount-1].pid == pid && gantt[gcount-1].end == s) {
        gantt[gcount-1].end = e;           /* merge consecutive slices */
        return;
    }
    gantt[gcount].pid = pid; gantt[gcount].start = s; gantt[gcount].end = e;
    gcount++;
}

static void print_gantt(void)
{
    int i, j, w;
    char label[16];
    printf("\nGantt Chart:\n ");
    for (i = 0; i < gcount; i++) {
        w = (gantt[i].end - gantt[i].start) * 2;
        if (w < 5) w = 5;
        if (w > 11) w = 11;
        for (j = 0; j < w + 1; j++) putchar('-');
    }
    printf("\n|");
    for (i = 0; i < gcount; i++) {
        int dur = gantt[i].end - gantt[i].start;
        w = dur * 2; if (w < 5) w = 5;
        if (w > 11) w = 11;
        if (gantt[i].pid < 0) strcpy(label, "IDLE");
        else sprintf(label, "P%d", gantt[i].pid);
        int len = (int)strlen(label), left = (w - len) / 2;
        printf("%*s%s%*s|", left, "", label, w - len - left, "");
    }
    printf("\n ");
    for (i = 0; i < gcount; i++) {
        w = (gantt[i].end - gantt[i].start) * 2;
        if (w < 5) w = 5;
        if (w > 11) w = 11;
        for (j = 0; j < w + 1; j++) putchar('-');
    }
    printf("\n");
    for (i = 0; i < gcount; i++) {
        w = (gantt[i].end - gantt[i].start) * 2;
        if (w < 5) w = 5;
        if (w > 11) w = 11;
        printf("%-*d", w + 1, gantt[i].start);
    }
    if (gcount) printf("%d", gantt[gcount-1].end);
    printf("\n");
}

/* ---------- Core simulation ---------- */

static void sort_by_arrival(const Proc *p, int n, int *ord)
{
    int i, j, t;
    for (i = 0; i < n; i++) ord[i] = i;
    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (p[ord[j]].at > p[ord[j+1]].at) { t = ord[j]; ord[j] = ord[j+1]; ord[j+1] = t; }
}

/* key used to choose among ready processes (smaller = chosen first) */
static int key_of(const Proc *p, int algo)
{
    switch (algo) {
        case FCFS:    return p->at;
        case SJF:     return p->bt;
        case SRTF:    return p->rem;
        default:      return p->pr;       /* PRIO_NP / PRIO_P */
    }
}

static void simulate(int algo, const Proc *orig, int n, int quantum, Proc *p)
{
    int i, t = 0, done = 0;
    memcpy(p, orig, sizeof(Proc) * n);
    for (i = 0; i < n; i++) { p[i].rem = p[i].bt; p[i].first = -1; }
    gcount = 0;

    if (algo == RR) {
        int ord[MAX_P], q[MAX_P + 1], head = 0, tail = 0, cnt = 0, next = 0;
        sort_by_arrival(p, n, ord);
        #define PUSH(x) do { q[tail] = (x); tail = (tail + 1) % (MAX_P + 1); cnt++; } while (0)
        while (done < n) {
            while (next < n && p[ord[next]].at <= t) PUSH(ord[next++]);
            if (cnt == 0) {                       /* CPU idle until next arrival */
                int a = p[ord[next]].at;
                add_seg(-1, t, a); t = a; continue;
            }
            i = q[head]; head = (head + 1) % (MAX_P + 1); cnt--;
            if (p[i].first < 0) p[i].first = t;
            int run = p[i].rem < quantum ? p[i].rem : quantum;
            add_seg(p[i].pid, t, t + run);
            t += run; p[i].rem -= run;
            while (next < n && p[ord[next]].at <= t) PUSH(ord[next++]);  /* arrivals first */
            if (p[i].rem > 0) PUSH(i);
            else { p[i].ct = t; done++; }
        }
        #undef PUSH
    } else {
        int preemptive = (algo == SRTF || algo == PRIO_P);
        while (done < n) {
            int best = -1;
            for (i = 0; i < n; i++) {
                if (p[i].rem <= 0 || p[i].at > t) continue;
                if (best < 0 || key_of(&p[i], algo) < key_of(&p[best], algo) ||
                    (key_of(&p[i], algo) == key_of(&p[best], algo) && p[i].at < p[best].at))
                    best = i;
            }
            if (best < 0) {                       /* idle: jump to next arrival */
                int a = INT_MAX;
                for (i = 0; i < n; i++) if (p[i].rem > 0 && p[i].at < a) a = p[i].at;
                add_seg(-1, t, a); t = a; continue;
            }
            if (p[best].first < 0) p[best].first = t;
            int run = preemptive ? 1 : p[best].rem;
            add_seg(p[best].pid, t, t + run);
            t += run; p[best].rem -= run;
            if (p[best].rem == 0) { p[best].ct = t; done++; }
        }
    }
    for (i = 0; i < n; i++) {
        p[i].tat = p[i].ct - p[i].at;
        p[i].wt  = p[i].tat - p[i].bt;
        p[i].rt  = p[i].first - p[i].at;
    }
}

static Result summarize(const char *name, const Proc *p, int n)
{
    Result r; int i, busy = 0, total;
    double w = 0, t = 0, rt = 0;
    memset(&r, 0, sizeof r);
    strncpy(r.name, name, sizeof r.name - 1);
    for (i = 0; i < n; i++) { w += p[i].wt; t += p[i].tat; rt += p[i].rt; busy += p[i].bt; }
    r.awt = w / n; r.atat = t / n; r.art = rt / n;
    total = gcount ? gantt[gcount-1].end - gantt[0].start : 1;
    r.util = 100.0 * busy / total;
    for (i = 1; i < gcount; i++)
        if (gantt[i].pid >= 0 && gantt[i-1].pid >= 0) r.ctx++;
    return r;
}

static void print_table(const Proc *p, int n, const Result *r)
{
    int i;
    printf("\n%-5s %-4s %-4s %-4s | %-4s %-4s %-4s %-4s\n",
           "PID", "AT", "BT", "PR", "CT", "TAT", "WT", "RT");
    for (i = 0; i < n; i++)
        printf("P%-4d %-4d %-4d %-4d | %-4d %-4d %-4d %-4d\n",
               p[i].pid, p[i].at, p[i].bt, p[i].pr, p[i].ct, p[i].tat, p[i].wt, p[i].rt);
    printf("\nAvg Waiting Time    : %.2f\nAvg Turnaround Time : %.2f\nAvg Response Time   : %.2f\n"
           "CPU Utilization     : %.1f%%\nContext Switches    : %d\n",
           r->awt, r->atat, r->art, r->util, r->ctx);
}

static const char *algo_name(int a, char *buf, int q)
{
    switch (a) {
        case FCFS:    return "FCFS";
        case SJF:     return "SJF (NP)";
        case SRTF:    return "SRTF";
        case PRIO_NP: return "Priority (NP)";
        case PRIO_P:  return "Priority (P)";
        default:      sprintf(buf, "RR (q=%d)", q); return buf;
    }
}

static void run_one(int algo, const Proc *orig, int n, int q)
{
    Proc p[MAX_P]; char nb[32];
    simulate(algo, orig, n, q, p);
    Result r = summarize(algo_name(algo, nb, q), p, n);
    printf("\n=========== %s ===========", r.name);
    print_gantt();
    print_table(p, n, &r);
}

static void compare_all(const Proc *orig, int n, int q)
{
    Result res[6]; Proc p[MAX_P]; char nb[32];
    int a, best_w = 0, best_t = 0, best_r = 0;
    for (a = 0; a < 6; a++) {
        simulate(a, orig, n, q, p);
        res[a] = summarize(algo_name(a, nb, q), p, n);
        if (res[a].awt  < res[best_w].awt)  best_w = a;
        if (res[a].atat < res[best_t].atat) best_t = a;
        if (res[a].art  < res[best_r].art)  best_r = a;
    }
    printf("\n================ COMPARISON ================\n");
    printf("%-15s %8s %8s %8s %7s %5s\n", "Algorithm", "Avg WT", "Avg TAT", "Avg RT", "CPU%", "CS");
    for (a = 0; a < 6; a++)
        printf("%-15s %8.2f %8.2f %8.2f %6.1f%% %5d\n", res[a].name,
               res[a].awt, res[a].atat, res[a].art, res[a].util, res[a].ctx);
    printf("\nBest Avg WT  : %s\nBest Avg TAT : %s\nBest Avg RT  : %s\n",
           res[best_w].name, res[best_t].name, res[best_r].name);
}

/* ---------- Input ---------- */
static int read_int(const char *prompt, int lo, int hi)
{
    int v;
    for (;;) {
        printf("%s", prompt);
        if (scanf("%d", &v) == 1 && v >= lo && v <= hi) return v;
        printf("  Enter an integer between %d and %d.\n", lo, hi);
        int c; while ((c = getchar()) != '\n' && c != EOF);
        if (c == EOF) exit(0);
    }
}

static int input_processes(Proc *p)
{
    int i, n = read_int("Number of processes (1-50): ", 1, MAX_P);
    for (i = 0; i < n; i++) {
        char msg[64];
        p[i].pid = i + 1;
        printf("--- Process P%d ---\n", p[i].pid);
        p[i].at = read_int("  Arrival time : ", 0, 100000);
        p[i].bt = read_int("  Burst time   : ", 1, 100000);
        p[i].pr = read_int("  Priority (lower = higher): ", 0, 100000);
        (void)msg;
    }
    return n;
}

static int load_sample(Proc *p)
{
    int d[5][3] = {{0,8,3},{1,4,1},{2,9,4},{3,5,2},{4,2,5}}, i;
    for (i = 0; i < 5; i++) {
        p[i].pid = i + 1; p[i].at = d[i][0]; p[i].bt = d[i][1]; p[i].pr = d[i][2];
    }
    return 5;
}

int main(void)
{
    Proc procs[MAX_P];
    int n = 0, choice, q = 2;

    for (;;) {
        printf("\n===== CPU SCHEDULING SIMULATOR =====\n"
               " 1. Enter processes     2. Load sample data\n"
               " 3. FCFS                4. SJF (non-preemptive)\n"
               " 5. SRTF                6. Priority (non-preemptive)\n"
               " 7. Priority (preemptive) 8. Round Robin\n"
               " 9. Compare all algorithms\n"
               " 0. Exit\n");
        choice = read_int("Choice: ", 0, 9);
        if (choice == 0) break;
        if (choice == 1) { n = input_processes(procs); continue; }
        if (choice == 2) { n = load_sample(procs); printf("Loaded 5 sample processes.\n"); continue; }
        if (n == 0) { printf("Please enter or load processes first.\n"); continue; }
        if (choice == 8 || choice == 9) q = read_int("Time quantum: ", 1, 100000);
        if (choice == 9) compare_all(procs, n, q);
        else run_one(choice == 3 ? FCFS : choice == 4 ? SJF : choice == 5 ? SRTF :
                     choice == 6 ? PRIO_NP : choice == 7 ? PRIO_P : RR, procs, n, q);
    }
    return 0;
}
