#include <string.h>
#include <limits.h>
#include "multicore.h"
#include "globals.h"
#include "simulation.h"
#include "event_engine.h"
#include "output.h"

/* -----------------------------------------------------------------------
 * Multi-core simulation engine
 * ----------------------------------------------------------------------- */

/* Ready queue shared by all cores */
#define MC_RQ_MAX 1024
static int mc_rq[MC_RQ_MAX];
static int mc_rq_size = 0;

static void mc_rq_add(int idx)
{
    if (mc_rq_size < MC_RQ_MAX)
        mc_rq[mc_rq_size++] = idx;
}

static void mc_rq_remove(int idx)
{
    for (int i = 0; i < mc_rq_size; i++) {
        if (mc_rq[i] == idx) {
            mc_rq[i] = mc_rq[--mc_rq_size];
            return;
        }
    }
}

/* Per-core slot */
typedef struct {
    int busy;       /* 1 = running a process */
    int proc_idx;   /* index into procs[] */
    int free_at;    /* time when this core becomes free */
    int start_at;   /* time when current process started on this core */
    char last_pid[10]; /* PID of last process that ran on this core */
} CoreSlot;

/* Append a Gantt entry for a specific core */
static void mc_gantt_add(int core, const char *pid, int start, int end)
{
    if (start >= end) return;
    if (mc_g_cnt[core] >= MAX_GANTT) return;
    strncpy(mc_gantt[core][mc_g_cnt[core]].pid, pid,
            sizeof(mc_gantt[core][mc_g_cnt[core]].pid) - 1);
    mc_gantt[core][mc_g_cnt[core]].pid[sizeof(mc_gantt[core][mc_g_cnt[core]].pid) - 1] = '\0';
    mc_gantt[core][mc_g_cnt[core]].start = start;
    mc_gantt[core][mc_g_cnt[core]].end   = end;
    mc_g_cnt[core]++;
}

/* Try to dispatch processes to idle cores.
   select_next receives currently-running proc indices as exclude[]. */
static void try_dispatch(CoreSlot *cores, int time,
                          int (*select_next)(int t, int *excl, int nexcl),
                          int quantum)
{
    /* Build exclude list: indices of processes currently running */
    int exclude[MAX_CORES];
    int nexclude = 0;
    for (int c = 0; c < num_cores; c++) {
        if (cores[c].busy)
            exclude[nexclude++] = cores[c].proc_idx;
    }

    /* Try each idle core */
    for (int c = 0; c < num_cores; c++) {
        if (cores[c].busy) continue;

        int nxt = select_next(time, exclude, nexclude);
        if (nxt == -1) break;  /* nothing left to dispatch */

        mc_rq_remove(nxt);

        /* Context-switch overhead */
        int t2 = time;
        if (ctx_overhead > 0 && cores[c].last_pid[0] != '\0' &&
            strcmp(cores[c].last_pid, procs[nxt].pid) != 0)
        {
            mc_gantt_add(c, "CS", time, time + ctx_overhead);
            t2 = time + ctx_overhead;
        }

        /* Record response time */
        if (procs[nxt].response == -1)
            procs[nxt].response = t2 - procs[nxt].arrival;

        /* Accumulate waiting time since process entered ready queue */
        procs[nxt].waiting += t2 - procs[nxt].ready_since;

        cores[c].busy     = 1;
        cores[c].proc_idx = nxt;
        cores[c].start_at = t2;

        if (quantum > 0) {
            /* Round Robin: run for min(remaining, quantum) */
            int run = (procs[nxt].remaining < quantum) ? procs[nxt].remaining : quantum;
            cores[c].free_at = t2 + run;

            if (procs[nxt].remaining <= quantum) {
                /* Will finish within quantum */
                Event burst_ev;
                burst_ev.time     = t2 + procs[nxt].remaining;
                burst_ev.type     = EVENT_CPU_BURST_END;
                burst_ev.proc_idx = nxt;
                eq_push(burst_ev);
            } else {
                /* Timer will fire first */
                Event timer_ev;
                timer_ev.time     = t2 + quantum;
                timer_ev.type     = EVENT_TIMER_EXPIRED;
                timer_ev.proc_idx = nxt;
                eq_push(timer_ev);
            }
        } else {
            /* Non-preemptive: run to completion */
            cores[c].free_at = t2 + procs[nxt].remaining;
            Event burst_ev;
            burst_ev.time     = t2 + procs[nxt].remaining;
            burst_ev.type     = EVENT_CPU_BURST_END;
            burst_ev.proc_idx = nxt;
            eq_push(burst_ev);
        }

        /* Add to exclude so next iteration of this loop won't pick same proc */
        exclude[nexclude++] = nxt;
    }
}

/* Find which core is running process proc_idx; returns -1 if not found */
static int find_core(CoreSlot *cores, int proc_idx)
{
    for (int c = 0; c < num_cores; c++)
        if (cores[c].busy && cores[c].proc_idx == proc_idx)
            return c;
    return -1;
}

void run_multicore(const char *algo_name,
                   int (*select_next)(int time, int *exclude, int nexclude),
                   int quantum)
{
    /* Reset process state */
    reset();

    /* Reset per-core Gantt */
    for (int c = 0; c < num_cores; c++)
        mc_g_cnt[c] = 0;

    eq_init();
    mc_rq_size = 0;

    /* Push ARRIVAL events */
    for (int i = 0; i < n; i++) {
        Event e;
        e.time     = procs[i].arrival;
        e.type     = EVENT_ARRIVAL;
        e.proc_idx = i;
        eq_push(e);
    }

    /* Initialise core slots */
    CoreSlot cores[MAX_CORES];
    for (int c = 0; c < num_cores; c++) {
        cores[c].busy     = 0;
        cores[c].proc_idx = -1;
        cores[c].free_at  = 0;
        cores[c].start_at = 0;
        cores[c].last_pid[0] = '\0';
    }

    int done = 0;

    while (!eq_empty() || done < n) {
        if (eq_empty()) break;

        Event ev = eq_pop();
        int   t  = ev.time;
        int   p  = ev.proc_idx;

        switch (ev.type) {

        case EVENT_ARRIVAL:
            procs[p].ready_since = t;
            mc_rq_add(p);
            try_dispatch(cores, t, select_next, quantum);
            break;

        case EVENT_CPU_BURST_END: {
            int c = find_core(cores, p);
            if (c == -1) break;  /* stale event */

            /* Record Gantt entry for this burst */
            mc_gantt_add(c, procs[p].pid, cores[c].start_at, t);
            strncpy(cores[c].last_pid, procs[p].pid, sizeof(cores[c].last_pid) - 1);
            cores[c].last_pid[sizeof(cores[c].last_pid) - 1] = '\0';
            cores[c].busy = 0;

            procs[p].remaining = 0;

            if (procs[p].io_burst > 0) {
                /* Send to I/O */
                Event io_ev;
                io_ev.time     = t + procs[p].io_burst;
                io_ev.type     = EVENT_IO_END;
                io_ev.proc_idx = p;
                eq_push(io_ev);
            } else {
                procs[p].finished   = 1;
                procs[p].completion = t;
                procs[p].turnaround = t - procs[p].arrival;
                done++;
            }

            try_dispatch(cores, t, select_next, quantum);
            break;
        }

        case EVENT_IO_END:
            /* Process finishes I/O — since I/O happens once after the full
               CPU burst (remaining==0), the process is now done. */
            procs[p].finished   = 1;
            procs[p].completion = t;
            procs[p].turnaround = t - procs[p].arrival;
            done++;
            break;

        case EVENT_TIMER_EXPIRED: {
            int c = find_core(cores, p);
            if (c == -1) break;  /* stale event — process already finished */

            int elapsed = t - cores[c].start_at;
            procs[p].remaining -= elapsed;
            if (procs[p].remaining < 0) procs[p].remaining = 0;

            mc_gantt_add(c, procs[p].pid, cores[c].start_at, t);
            strncpy(cores[c].last_pid, procs[p].pid, sizeof(cores[c].last_pid) - 1);
            cores[c].last_pid[sizeof(cores[c].last_pid) - 1] = '\0';
            cores[c].busy = 0;

            if (procs[p].remaining > 0) {
                procs[p].ready_since = t;
                mc_rq_add(p);
            }

            try_dispatch(cores, t, select_next, quantum);
            break;
        }

        default:
            break;
        }
    }

    /* Fix up turnaround for any processes not yet computed */
    for (int i = 0; i < n; i++) {
        if (procs[i].finished && procs[i].turnaround == 0 && procs[i].completion > 0)
            procs[i].turnaround = procs[i].completion - procs[i].arrival;
        if (procs[i].waiting < 0) procs[i].waiting = 0;
    }

    print_multicore_results(algo_name);
}
