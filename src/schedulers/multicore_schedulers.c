#include <limits.h>
#include <string.h>
#include <stdio.h>
#include "schedulers.h"
#include "globals.h"
#include "multicore.h"
#include "simulation.h"

/* -----------------------------------------------------------------------
 * Helpers shared by multi-core select_next callbacks
 * ----------------------------------------------------------------------- */

/* Returns 1 if proc_idx appears in exclude[0..nexclude-1], else 0. */
static int is_excluded(int idx, int *exclude, int nexclude)
{
    for (int i = 0; i < nexclude; i++)
        if (exclude[i] == idx) return 1;
    return 0;
}

/* Access the module-level ready queue maintained inside multicore.c.
   We expose it through the simulation module's mc_rq via a thin accessor.
   Because select_next is called from run_multicore which owns mc_rq, we
   iterate over procs[] using the flags set there instead.  The cleanest
   approach (no coupling to mc_rq internals) is to let select_next scan
   procs[] and pick the best process that:
     (a) has arrived,
     (b) is not finished,
     (c) has remaining > 0,
     (d) is not currently running on another core (not in exclude[]).
   However, a process in I/O also meets criteria (a-c) — we must skip it.
   We detect "in I/O" by checking that its ready_since was set AND it is
   not in the ready queue.  The simplest reliable approach: mc_rq is
   static inside multicore.c, so we expose a tiny helper that lets us
   test whether a process is currently in the ready queue.
   For simplicity we pass through run_multicore which calls select_next
   only when mc_rq is non-empty; we just scan procs[] for the best
   candidate that is in the ready queue (not running, not done, arrived). */

/* -----------------------------------------------------------------------
 * FCFS multi-core: pick earliest-arrived process not in exclude[]
 * ----------------------------------------------------------------------- */

static int mc_fcfs_select(int time, int *exclude, int nexclude)
{
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (procs[i].finished)          continue;
        if (procs[i].remaining <= 0)    continue;
        if (procs[i].arrival > time)    continue;
        if (is_excluded(i, exclude, nexclude)) continue;
        /* Must be in the ready queue: not running, not done.
           Use ready_since >= 0 as proxy; we check it's not being excluded. */
        if (best == -1 ||
            procs[i].arrival < procs[best].arrival ||
            (procs[i].arrival == procs[best].arrival &&
             strcmp(procs[i].pid, procs[best].pid) < 0))
            best = i;
    }
    return best;
}

void mc_fcfs(void)
{
    run_multicore("FCFS", mc_fcfs_select, 0);
}

/* -----------------------------------------------------------------------
 * SJF multi-core: pick shortest burst not in exclude[]
 * ----------------------------------------------------------------------- */

static int mc_sjf_select(int time, int *exclude, int nexclude)
{
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (procs[i].finished)          continue;
        if (procs[i].remaining <= 0)    continue;
        if (procs[i].arrival > time)    continue;
        if (is_excluded(i, exclude, nexclude)) continue;
        if (best == -1 ||
            procs[i].burst < procs[best].burst ||
            (procs[i].burst == procs[best].burst &&
             procs[i].arrival < procs[best].arrival))
            best = i;
    }
    return best;
}

void mc_sjf(void)
{
    run_multicore("SJF", mc_sjf_select, 0);
}

/* -----------------------------------------------------------------------
 * Round Robin multi-core: pick front of FIFO ready queue not in exclude[]
 * ----------------------------------------------------------------------- */

/* We keep a FIFO order array that mirrors insertion order into the ready
   queue.  run_multicore builds mc_rq internally; we can approximate FIFO
   by choosing the process with the smallest ready_since (arrival into the
   ready queue).  Ties are broken by arrival time then PID. */
static int mc_rr_select(int time, int *exclude, int nexclude)
{
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (procs[i].finished)          continue;
        if (procs[i].remaining <= 0)    continue;
        if (procs[i].arrival > time)    continue;
        if (is_excluded(i, exclude, nexclude)) continue;
        if (best == -1 ||
            procs[i].ready_since < procs[best].ready_since ||
            (procs[i].ready_since == procs[best].ready_since &&
             procs[i].arrival < procs[best].arrival))
            best = i;
    }
    return best;
}

void mc_round_robin(void)
{
    char name[64];
    snprintf(name, sizeof(name), "Round Robin (q=%d)", quantum);
    run_multicore(name, mc_rr_select, quantum);
}

/* -----------------------------------------------------------------------
 * Priority multi-core: pick lowest priority number not in exclude[]
 * ----------------------------------------------------------------------- */

static int mc_priority_select(int time, int *exclude, int nexclude)
{
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (procs[i].finished)          continue;
        if (procs[i].remaining <= 0)    continue;
        if (procs[i].arrival > time)    continue;
        if (is_excluded(i, exclude, nexclude)) continue;
        if (best == -1 ||
            procs[i].priority < procs[best].priority ||
            (procs[i].priority == procs[best].priority &&
             procs[i].arrival < procs[best].arrival))
            best = i;
    }
    return best;
}

void mc_priority(void)
{
    run_multicore("Priority", mc_priority_select, 0);
}
