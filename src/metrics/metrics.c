#include <string.h>
#include "metrics.h"
#include "globals.h"

Metrics compute_metrics(void)
{
    Metrics m = {0};

    double sum_wait = 0, sum_ta = 0, sum_resp = 0;
    for (int i = 0; i < n; i++) {
        sum_wait += procs[i].waiting;
        sum_ta   += procs[i].turnaround;
        sum_resp += procs[i].response;
    }
    m.avg_wait       = sum_wait / n;
    m.avg_turnaround = sum_ta   / n;
    m.avg_response   = sum_resp / n;

    int total_time = (g_cnt > 0) ? gantt[g_cnt - 1].end : 1;

    /* CPU utilization: sum of non-IDLE, non-CS gantt durations */
    double cpu_busy = 0;
    int    cs_count = 0;
    for (int i = 0; i < g_cnt; i++) {
        if (strcmp(gantt[i].pid, "IDLE") == 0) continue;
        if (strcmp(gantt[i].pid, "CS")   == 0) { cs_count++; continue; }
        cpu_busy += gantt[i].end - gantt[i].start;
    }

    /* when overhead is 0 there are no CS entries; count pid transitions instead */
    if (ctx_overhead == 0) {
        cs_count = 0;
        const char *prev = NULL;
        for (int i = 0; i < g_cnt; i++) {
            if (strcmp(gantt[i].pid, "IDLE") == 0) { prev = NULL; continue; }
            if (prev != NULL && strcmp(prev, gantt[i].pid) != 0) cs_count++;
            prev = gantt[i].pid;
        }
    }

    m.cpu_utilization  = (total_time > 0) ? (cpu_busy / total_time * 100.0) : 0.0;
    m.throughput       = (total_time > 0) ? ((double)n / total_time)         : 0.0;
    m.context_switches = cs_count;

    return m;
}
