#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "output.h"
#include "globals.h"
#include "metrics.h"
#include "csv.h"

/* Forward declaration for the internal per-core Gantt printer */
static void print_gantt_core(int core_id);

void print_gantt(void)
{
    if (g_cnt == 0) return;

    /* top border */
    printf("  ");
    for (int i = 0; i < g_cnt; i++) {
        printf("+");
        for (int c = 0; c < GANTT_CW; c++) printf("-");
    }
    printf("+\n");

    /* PID labels centered in each cell */
    printf("  ");
    for (int i = 0; i < g_cnt; i++) {
        int len   = (int)strlen(gantt[i].pid);
        int pad   = GANTT_CW - len;
        int left  = pad / 2;
        int right = pad - left;
        printf("|");
        for (int c = 0; c < left;  c++) printf(" ");
        printf("%s", gantt[i].pid);
        for (int c = 0; c < right; c++) printf(" ");
    }
    printf("|\n");

    /* bottom border */
    printf("  ");
    for (int i = 0; i < g_cnt; i++) {
        printf("+");
        for (int c = 0; c < GANTT_CW; c++) printf("-");
    }
    printf("+\n");

    /* time markers using a char buffer for correct alignment
     * each cell occupies (GANTT_CW + 1) chars (cell width + leading border char) */
    int   buf_len = g_cnt * (GANTT_CW + 1) + 20;
    char *buf     = (char *)calloc((size_t)buf_len, 1);
    if (!buf) return;
    memset(buf, ' ', (size_t)(buf_len - 1));
    buf[buf_len - 1] = '\0';

    char tmp[16];
    int  tlen;

    /* start time of first entry at position 0 */
    tlen = snprintf(tmp, sizeof(tmp), "%d", gantt[0].start);
    for (int k = 0; k < tlen; k++) buf[k] = tmp[k];

    /* end time of each entry at position (i+1)*(GANTT_CW+1) */
    for (int i = 0; i < g_cnt; i++) {
        int pos = (i + 1) * (GANTT_CW + 1);
        tlen = snprintf(tmp, sizeof(tmp), "%d", gantt[i].end);
        for (int k = 0; k < tlen && (pos + k) < buf_len - 1; k++)
            buf[pos + k] = tmp[k];
    }

    /* trim trailing spaces */
    int last = 0;
    for (int i = 0; i < buf_len - 1; i++)
        if (buf[i] != ' ') last = i;
    buf[last + 1] = '\0';

    printf("  %s\n\n", buf);
    free(buf);
}

void print_results(const char *algo_name)
{
    printf("==========================================\n");
    printf(" Algorithm: %s\n", algo_name);
    printf("==========================================\n");

    print_gantt();

    printf("  %-8s %7s  %5s  %7s  %10s  %8s\n",
           "PID", "Arrival", "Burst", "Waiting", "Turnaround", "Response");
    printf("  ------  -------  -----  -------  ----------  --------\n");

    for (int i = 0; i < n; i++) {
        printf("  %-8s %7d  %5d  %7d  %10d  %8d\n",
               procs[i].pid,
               procs[i].arrival,
               procs[i].burst,
               procs[i].waiting,
               procs[i].turnaround,
               procs[i].response);
    }

    Metrics m = compute_metrics();
    printf("\n");
    printf("  Avg Waiting Time:          %.2f\n",           m.avg_wait);
    printf("  Avg Turnaround Time:       %.2f\n",           m.avg_turnaround);
    printf("  Avg Response Time:         %.2f\n",           m.avg_response);
    printf("  CPU Utilization:           %.2f%%\n",         m.cpu_utilization);
    printf("  Throughput:                %.4f proc/unit\n", m.throughput);
    printf("  Context Switches:          %d\n\n",           m.context_switches);

    /* CSV export if requested */
    if (csv_output[0] != '\0')
        csv_append_result(csv_output, algo_name);
}

/* -----------------------------------------------------------------------
 * Multi-core output helpers
 * ----------------------------------------------------------------------- */

/* Print the Gantt chart for a single core using mc_gantt[core_id] */
static void print_gantt_core(int core_id)
{
    int cnt = mc_g_cnt[core_id];
    if (cnt == 0) return;

    GanttEntry *g = mc_gantt[core_id];

    /* top border */
    printf("  ");
    for (int i = 0; i < cnt; i++) {
        printf("+");
        for (int c = 0; c < GANTT_CW; c++) printf("-");
    }
    printf("+\n");

    /* PID labels centered in each cell */
    printf("  ");
    for (int i = 0; i < cnt; i++) {
        int len   = (int)strlen(g[i].pid);
        int pad   = GANTT_CW - len;
        int left  = pad / 2;
        int right = pad - left;
        printf("|");
        for (int c = 0; c < left;  c++) printf(" ");
        printf("%s", g[i].pid);
        for (int c = 0; c < right; c++) printf(" ");
    }
    printf("|\n");

    /* bottom border */
    printf("  ");
    for (int i = 0; i < cnt; i++) {
        printf("+");
        for (int c = 0; c < GANTT_CW; c++) printf("-");
    }
    printf("+\n");

    /* time markers */
    int   buf_len = cnt * (GANTT_CW + 1) + 20;
    char *buf     = (char *)calloc((size_t)buf_len, 1);
    if (!buf) return;
    memset(buf, ' ', (size_t)(buf_len - 1));
    buf[buf_len - 1] = '\0';

    char tmp[16];
    int  tlen;

    tlen = snprintf(tmp, sizeof(tmp), "%d", g[0].start);
    for (int k = 0; k < tlen; k++) buf[k] = tmp[k];

    for (int i = 0; i < cnt; i++) {
        int pos = (i + 1) * (GANTT_CW + 1);
        tlen = snprintf(tmp, sizeof(tmp), "%d", g[i].end);
        for (int k = 0; k < tlen && (pos + k) < buf_len - 1; k++)
            buf[pos + k] = tmp[k];
    }

    /* trim trailing spaces */
    int last = 0;
    for (int i = 0; i < buf_len - 1; i++)
        if (buf[i] != ' ') last = i;
    buf[last + 1] = '\0';

    printf("  %s\n\n", buf);
    free(buf);
}

void print_multicore_results(const char *algo_name)
{
    printf("==========================================\n");
    printf(" Algorithm: %s (%d cores)\n", algo_name, num_cores);
    printf("==========================================\n\n");

    /* Print per-core Gantt charts */
    for (int c = 0; c < num_cores; c++) {
        printf("  Core %d:\n", c);
        print_gantt_core(c);
    }

    /* Per-process table */
    printf("  %-8s %7s  %5s  %7s  %10s  %8s\n",
           "PID", "Arrival", "Burst", "Waiting", "Turnaround", "Response");
    printf("  ------  -------  -----  -------  ----------  --------\n");

    for (int i = 0; i < n; i++) {
        printf("  %-8s %7d  %5d  %7d  %10d  %8d\n",
               procs[i].pid,
               procs[i].arrival,
               procs[i].burst,
               procs[i].waiting,
               procs[i].turnaround,
               procs[i].response);
    }

    /* Compute summary metrics */
    double sum_wait = 0, sum_ta = 0, sum_resp = 0;
    for (int i = 0; i < n; i++) {
        sum_wait += procs[i].waiting;
        sum_ta   += procs[i].turnaround;
        sum_resp += procs[i].response;
    }
    double avg_wait = sum_wait / n;
    double avg_ta   = sum_ta   / n;
    double avg_resp = sum_resp / n;

    /* Find total simulation time (max end across all cores) */
    int total_time = 0;
    for (int c = 0; c < num_cores; c++) {
        int cnt = mc_g_cnt[c];
        if (cnt > 0 && mc_gantt[c][cnt - 1].end > total_time)
            total_time = mc_gantt[c][cnt - 1].end;
    }
    if (total_time == 0) total_time = 1;

    /* CPU utilization across all cores */
    double cpu_busy = 0;
    int    cs_count = 0;
    for (int c = 0; c < num_cores; c++) {
        const char *prev_pid = NULL;
        for (int i = 0; i < mc_g_cnt[c]; i++) {
            GanttEntry *ge = &mc_gantt[c][i];
            if (strcmp(ge->pid, "IDLE") == 0) { prev_pid = NULL; continue; }
            if (strcmp(ge->pid, "CS")   == 0) {
                cs_count++;
                prev_pid = NULL;
                continue;
            }
            cpu_busy += ge->end - ge->start;
            if (ctx_overhead == 0) {
                if (prev_pid != NULL && strcmp(prev_pid, ge->pid) != 0)
                    cs_count++;
            }
            prev_pid = ge->pid;
        }
    }

    double cpu_util  = (cpu_busy / ((double)total_time * num_cores)) * 100.0;
    double throughput = (double)n / total_time;

    printf("\n");
    printf("  Avg Waiting Time:          %.2f\n",           avg_wait);
    printf("  Avg Turnaround Time:       %.2f\n",           avg_ta);
    printf("  Avg Response Time:         %.2f\n",           avg_resp);
    printf("  CPU Utilization:           %.2f%%\n",         cpu_util);
    printf("  Throughput:                %.4f proc/unit\n", throughput);
    printf("  Context Switches:          %d\n\n",           cs_count);
}
