#include <limits.h>
#include <string.h>
#include "schedulers.h"
#include "globals.h"
#include "simulation.h"
#include "output.h"

void sjf(void)
{
    reset();

    int  time = 0, done = 0;
    char last_pid[10];
    last_pid[0] = '\0';

    while (done < n) {
        /* pick arrived, unfinished process with shortest burst */
        int sel = -1;
        for (int i = 0; i < n; i++) {
            if (procs[i].finished || procs[i].arrival > time) continue;
            if (sel == -1 ||
                procs[i].burst < procs[sel].burst ||
                (procs[i].burst == procs[sel].burst &&
                 procs[i].arrival < procs[sel].arrival))
                sel = i;
        }

        if (sel == -1) {
            /* no process ready – advance to next arrival */
            int next = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!procs[i].finished && procs[i].arrival < next)
                    next = procs[i].arrival;
            gantt_add("IDLE", time, next);
            time        = next;
            last_pid[0] = '\0';
            continue;
        }

        if (last_pid[0] != '\0')
            time = do_ctx_switch(time, last_pid, procs[sel].pid);

        procs[sel].response = time - procs[sel].arrival;

        gantt_add(procs[sel].pid, time, time + procs[sel].burst);
        time += procs[sel].burst;

        procs[sel].completion = time;
        procs[sel].turnaround = procs[sel].completion - procs[sel].arrival;
        procs[sel].waiting    = procs[sel].turnaround  - procs[sel].burst;
        procs[sel].finished   = 1;
        done++;

        strncpy(last_pid, procs[sel].pid, sizeof(last_pid) - 1);
        last_pid[sizeof(last_pid) - 1] = '\0';
    }

    print_results("SJF (Non-Preemptive)");
}
