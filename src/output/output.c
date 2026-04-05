#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "output.h"
#include "globals.h"
#include "metrics.h"
#include "csv.h"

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
