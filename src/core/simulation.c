#include <string.h>
#include "simulation.h"
#include "globals.h"

void reset(void)
{
    for (int i = 0; i < n; i++) {
        procs[i].remaining  = procs[i].burst;
        procs[i].waiting    = 0;
        procs[i].turnaround = 0;
        procs[i].response   = -1;
        procs[i].completion = 0;
        procs[i].finished   = 0;
    }
    g_cnt = 0;
}

void gantt_add(const char *pid, int start, int end)
{
    if (start >= end || g_cnt >= MAX_GANTT) return;
    strncpy(gantt[g_cnt].pid, pid, sizeof(gantt[g_cnt].pid) - 1);
    gantt[g_cnt].pid[sizeof(gantt[g_cnt].pid) - 1] = '\0';
    gantt[g_cnt].start = start;
    gantt[g_cnt].end   = end;
    g_cnt++;
}

int do_ctx_switch(int time, const char *last_pid, const char *next_pid)
{
    if (ctx_overhead > 0 && last_pid != NULL &&
        strcmp(last_pid, next_pid) != 0)
    {
        gantt_add("CS", time, time + ctx_overhead);
        return time + ctx_overhead;
    }
    return time;
}

int cmp_arrival(const void *a, const void *b)
{
    const Process *pa = (const Process *)a;
    const Process *pb = (const Process *)b;
    if (pa->arrival != pb->arrival) return pa->arrival - pb->arrival;
    return strcmp(pa->pid, pb->pid);
}
