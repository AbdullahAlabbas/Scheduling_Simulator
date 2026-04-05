#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "schedulers.h"
#include "globals.h"
#include "simulation.h"
#include "output.h"

void round_robin(void)
{
    reset();
    qsort(procs, (size_t)n, sizeof(Process), cmp_arrival);

    int *queue = (int *)malloc(MAX_QUEUE * sizeof(int));
    if (!queue) { fprintf(stderr, "malloc failed\n"); return; }
    int q_front = 0, q_back = 0;

    int in_queue[MAX_PROC];
    memset(in_queue, 0, sizeof(in_queue));

    int  time     = 0, done = 0, next_arr = 0;
    char last_pid[10];
    last_pid[0] = '\0';

    /* enqueue processes that arrive at time 0 */
    while (next_arr < n && procs[next_arr].arrival <= time) {
        queue[q_back++] = next_arr;
        in_queue[next_arr++] = 1;
    }

    while (done < n) {
        if (q_front == q_back) {
            /* queue empty – advance to next arrival */
            int next_t = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!procs[i].finished && procs[i].arrival < next_t)
                    next_t = procs[i].arrival;
            gantt_add("IDLE", time, next_t);
            time        = next_t;
            last_pid[0] = '\0';

            while (next_arr < n && procs[next_arr].arrival <= time) {
                if (!in_queue[next_arr] && !procs[next_arr].finished) {
                    queue[q_back++] = next_arr;
                    in_queue[next_arr] = 1;
                }
                next_arr++;
            }
            continue;
        }

        int idx = queue[q_front++];
        in_queue[idx] = 0;

        if (last_pid[0] != '\0' && strcmp(last_pid, procs[idx].pid) != 0)
            time = do_ctx_switch(time, last_pid, procs[idx].pid);

        if (procs[idx].response == -1)
            procs[idx].response = time - procs[idx].arrival;

        int run = (procs[idx].remaining < quantum) ? procs[idx].remaining : quantum;
        gantt_add(procs[idx].pid, time, time + run);
        time                 += run;
        procs[idx].remaining -= run;

        /* enqueue processes that arrived during this slice */
        while (next_arr < n && procs[next_arr].arrival <= time) {
            if (!in_queue[next_arr] && !procs[next_arr].finished) {
                queue[q_back++] = next_arr;
                in_queue[next_arr] = 1;
            }
            next_arr++;
        }

        if (procs[idx].remaining > 0) {
            queue[q_back++] = idx;
            in_queue[idx]   = 1;
        } else {
            procs[idx].finished   = 1;
            procs[idx].completion = time;
            procs[idx].turnaround = time - procs[idx].arrival;
            procs[idx].waiting    = procs[idx].turnaround - procs[idx].burst;
            done++;
        }

        strncpy(last_pid, procs[idx].pid, sizeof(last_pid) - 1);
        last_pid[sizeof(last_pid) - 1] = '\0';
    }

    free(queue);

    char name[32];
    snprintf(name, sizeof(name), "Round Robin (q=%d)", quantum);
    print_results(name);
}
