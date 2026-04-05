#include <limits.h>
#include <string.h>
#include "schedulers.h"
#include "globals.h"
#include "simulation.h"
#include "output.h"

#define AGING_INTERVAL 10  /* decrease effective priority every N wait units */

void priority_sched(void)
{
    reset();

    /* effective_priority tracks aging; start equal to base priority */
    int eff_prio[MAX_PROC];
    int wait_accum[MAX_PROC];  /* accumulated waiting since last aging tick */
    int in_ready[MAX_PROC];

    for (int i = 0; i < n; i++) {
        eff_prio[i]   = procs[i].priority;
        wait_accum[i] = 0;
        in_ready[i]   = 0;
    }

    int  time = 0, done = 0;
    char last_pid[10];
    last_pid[0] = '\0';

    while (done < n) {
        /* Mark newly arrived processes as in ready queue */
        for (int i = 0; i < n; i++) {
            if (!procs[i].finished && !in_ready[i] && procs[i].arrival <= time)
                in_ready[i] = 1;
        }

        /* pick arrived, unfinished process with highest effective priority */
        int sel = -1;
        for (int i = 0; i < n; i++) {
            if (procs[i].finished || !in_ready[i]) continue;
            if (sel == -1 ||
                eff_prio[i] < eff_prio[sel] ||
                (eff_prio[i] == eff_prio[sel] &&
                 procs[i].arrival < procs[sel].arrival))
                sel = i;
        }

        if (sel == -1) {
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
        in_ready[sel]       = 0;  /* removed from ready queue */

        /* Apply aging to all other waiting processes during this burst.
           We approximate by applying aging once for each AGING_INTERVAL
           units of the selected process's burst. */
        int burst_time = procs[sel].burst;
        for (int i = 0; i < n; i++) {
            if (i == sel || procs[i].finished || !in_ready[i]) continue;
            wait_accum[i] += burst_time;
            int boosts = wait_accum[i] / AGING_INTERVAL;
            if (boosts > 0) {
                eff_prio[i] -= boosts;
                if (eff_prio[i] < 1) eff_prio[i] = 1;
                wait_accum[i] %= AGING_INTERVAL;
            }
        }

        gantt_add(procs[sel].pid, time, time + procs[sel].burst);
        time += procs[sel].burst;

        procs[sel].completion = time;
        procs[sel].turnaround = procs[sel].completion - procs[sel].arrival;
        procs[sel].waiting    = procs[sel].turnaround  - procs[sel].burst;
        procs[sel].finished   = 1;
        /* Reset aging for next selection */
        eff_prio[sel]   = procs[sel].priority;
        wait_accum[sel] = 0;
        done++;

        strncpy(last_pid, procs[sel].pid, sizeof(last_pid) - 1);
        last_pid[sizeof(last_pid) - 1] = '\0';
    }

    print_results("Priority (Non-Preemptive, Aging)");
}
