#include <string.h>
#include "schedulers.h"
#include "globals.h"
#include "simulation.h"
#include "output.h"

void fcfs(void)
{
    reset();
    qsort(procs, (size_t)n, sizeof(Process), cmp_arrival);

    int  time = 0;
    char last_pid[10];
    last_pid[0] = '\0';

    for (int i = 0; i < n; i++) {
        if (time < procs[i].arrival) {
            gantt_add("IDLE", time, procs[i].arrival);
            time        = procs[i].arrival;
            last_pid[0] = '\0';   /* no CS after idle */
        }

        if (last_pid[0] != '\0')
            time = do_ctx_switch(time, last_pid, procs[i].pid);

        procs[i].response = time - procs[i].arrival;

        gantt_add(procs[i].pid, time, time + procs[i].burst);
        time += procs[i].burst;

        procs[i].completion = time;
        procs[i].turnaround = procs[i].completion - procs[i].arrival;
        procs[i].waiting    = procs[i].turnaround  - procs[i].burst;

        strncpy(last_pid, procs[i].pid, sizeof(last_pid) - 1);
        last_pid[sizeof(last_pid) - 1] = '\0';
    }

    print_results("FCFS");
}
