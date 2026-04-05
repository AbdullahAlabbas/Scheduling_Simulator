#include <limits.h>
#include <string.h>
#include "schedulers.h"
#include "globals.h"
#include "simulation.h"
#include "output.h"

/*
 * Preemptive Priority Scheduler (step-by-step simulation)
 *
 * - Processes with lower priority number preempt the current running process.
 * - I/O: when a process finishes its CPU burst and has io_burst > 0, it
 *   enters I/O for io_burst time units, then re-enters the ready queue.
 *   I/O happens only once per process.
 * - Context switch overhead is applied on each process switch.
 */

typedef enum {
    PS_NOT_YET,   /* has not arrived yet */
    PS_READY,     /* in ready queue */
    PS_RUNNING,   /* on CPU */
    PS_IO,        /* doing I/O */
    PS_DONE       /* finished */
} PState;

void priority_preemptive(void)
{
    reset();

    PState state[MAX_PROC];
    int    io_end_t[MAX_PROC];  /* time when I/O finishes */
    int    did_io[MAX_PROC];    /* 1 if process already completed its I/O burst */

    for (int i = 0; i < n; i++) {
        state[i]    = PS_NOT_YET;
        io_end_t[i] = 0;
        did_io[i]   = 0;
    }

    int  time = 0, done = 0;
    int  cpu  = -1;             /* index of process currently on CPU */
    char last_pid[10];
    last_pid[0] = '\0';
    int  cpu_slice_start = 0;

    /* Upper bound on simulation time */
    int max_time = 1;
    for (int i = 0; i < n; i++)
        max_time += procs[i].burst + procs[i].io_burst + procs[i].arrival + 10;

    while (done < n && time <= max_time) {

        /* --- Step 1: Handle process arrivals --- */
        for (int i = 0; i < n; i++) {
            if (state[i] == PS_NOT_YET && procs[i].arrival <= time) {
                state[i]             = PS_READY;
                procs[i].ready_since = procs[i].arrival;
            }
        }

        /* --- Step 2: Handle I/O completions --- */
        for (int i = 0; i < n; i++) {
            if (state[i] == PS_IO && io_end_t[i] <= time) {
                if (procs[i].remaining == 0) {
                    /* No more CPU work after I/O: process is fully done */
                    state[i]            = PS_DONE;
                    procs[i].finished   = 1;
                    procs[i].completion = io_end_t[i];
                    procs[i].turnaround = io_end_t[i] - procs[i].arrival;
                    done++;
                } else {
                    state[i]             = PS_READY;
                    procs[i].ready_since = time > io_end_t[i] ? time : io_end_t[i];
                }
            }
        }

        /* --- Step 3: Select best READY process (lowest priority number) --- */
        int sel = -1;
        for (int i = 0; i < n; i++) {
            if (state[i] != PS_READY) continue;
            if (sel == -1 ||
                procs[i].priority < procs[sel].priority ||
                (procs[i].priority == procs[sel].priority &&
                 procs[i].arrival  <  procs[sel].arrival))
                sel = i;
        }

        /* --- Step 4: Preemption check ---
         *   If a READY process has higher priority than the running process,
         *   preempt the current one. */
        if (cpu != -1 && sel != -1 && sel != cpu &&
            procs[sel].priority < procs[cpu].priority)
        {
            /* Close the current Gantt entry */
            if (time > cpu_slice_start)
                gantt_add(procs[cpu].pid, cpu_slice_start, time);

            /* Put preempted process back in ready queue */
            state[cpu]             = PS_READY;
            procs[cpu].ready_since = time;

            strncpy(last_pid, procs[cpu].pid, sizeof(last_pid) - 1);
            last_pid[sizeof(last_pid) - 1] = '\0';
            cpu = -1;
        }

        /* --- Step 5: Dispatch if CPU idle --- */
        if (cpu == -1 && sel != -1) {
            /* Apply context switch overhead (only when switching away from a process) */
            int t2 = (last_pid[0] != '\0') ?
                     do_ctx_switch(time, last_pid, procs[sel].pid) : time;
            if (t2 > time) {
                /* During context switch, handle arrivals and I/O completions */
                time = t2;
                for (int i = 0; i < n; i++) {
                    if (state[i] == PS_NOT_YET && procs[i].arrival <= time) {
                        state[i]             = PS_READY;
                        procs[i].ready_since = procs[i].arrival;
                    }
                    if (state[i] == PS_IO && io_end_t[i] <= time) {
                        state[i]             = PS_READY;
                        procs[i].ready_since = io_end_t[i];
                    }
                }
            }

            /* Accumulate waiting time */
            procs[sel].waiting += time - procs[sel].ready_since;
            if (procs[sel].waiting < 0) procs[sel].waiting = 0;

            /* First time getting CPU = response time */
            if (procs[sel].response == -1)
                procs[sel].response = time - procs[sel].arrival;

            state[sel]      = PS_RUNNING;
            cpu             = sel;
            cpu_slice_start = time;
        }

        /* --- Step 6: Advance simulation by one tick --- */
        if (cpu != -1) {
            procs[cpu].remaining--;
            time++;

            if (procs[cpu].remaining == 0) {
                /* CPU burst complete */
                gantt_add(procs[cpu].pid, cpu_slice_start, time);
                strncpy(last_pid, procs[cpu].pid, sizeof(last_pid) - 1);
                last_pid[sizeof(last_pid) - 1] = '\0';

                if (procs[cpu].io_burst > 0 && !did_io[cpu]) {
                    /* Send to I/O (one-time) */
                    did_io[cpu]   = 1;
                    state[cpu]    = PS_IO;
                    io_end_t[cpu] = time + procs[cpu].io_burst;
                } else {
                    /* Process is fully done */
                    state[cpu]            = PS_DONE;
                    procs[cpu].finished   = 1;
                    procs[cpu].completion = time;
                    procs[cpu].turnaround = time - procs[cpu].arrival;
                    done++;
                }
                cpu             = -1;
                cpu_slice_start = time;
            }
        } else {
            /* CPU is idle: check if anything is active */
            int any_active = 0;
            for (int i = 0; i < n; i++)
                if (state[i] != PS_DONE) { any_active = 1; break; }
            if (!any_active) break;

            /* Jump ahead to the next interesting event */
            int next_t = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (state[i] == PS_NOT_YET && procs[i].arrival < next_t)
                    next_t = procs[i].arrival;
                if (state[i] == PS_IO && io_end_t[i] < next_t)
                    next_t = io_end_t[i];
            }

            if (next_t != INT_MAX && next_t > time) {
                gantt_add("IDLE", time, next_t);
                last_pid[0] = '\0';
                time = next_t;
            } else {
                time++;  /* should rarely happen */
            }
        }
    }

    /* Compute turnaround for processes that finished */
    for (int i = 0; i < n; i++) {
        if (procs[i].finished && procs[i].turnaround == 0 && procs[i].completion > 0)
            procs[i].turnaround = procs[i].completion - procs[i].arrival;
    }

    print_results("Priority (Preemptive)");
}
