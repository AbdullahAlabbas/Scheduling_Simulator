#include <string.h>
#include <limits.h>
#include "simulation.h"
#include "globals.h"
#include "event_engine.h"
#include "output.h"

void reset(void)
{
    for (int i = 0; i < n; i++) {
        procs[i].remaining   = procs[i].burst;
        procs[i].waiting     = 0;
        procs[i].turnaround  = 0;
        procs[i].response    = -1;
        procs[i].completion  = 0;
        procs[i].finished    = 0;
        procs[i].age         = 0;
        procs[i].ready_since = 0;
    }
    g_cnt = 0;
}

void gantt_add(const char *pid, int start, int end)
{
    if (start >= end || g_cnt >= MAX_GANTT) return;
    strncpy(gantt[g_cnt].pid, pid, sizeof(gantt[g_cnt].pid) - 1);
    gantt[g_cnt].pid[sizeof(gantt[g_cnt].pid) - 1] = '\0';
    gantt[g_cnt].start = start;
    gantt[g_cnt].end   = end;
    g_cnt++;
}

int do_ctx_switch(int time, const char *last_pid, const char *next_pid)
{
    if (ctx_overhead > 0 && last_pid != NULL &&
        strcmp(last_pid, next_pid) != 0)
    {
        gantt_add("CS", time, time + ctx_overhead);
        return time + ctx_overhead;
    }
    return time;
}

int cmp_arrival(const void *a, const void *b)
{
    const Process *pa = (const Process *)a;
    const Process *pb = (const Process *)b;
    if (pa->arrival != pb->arrival) return pa->arrival - pb->arrival;
    return strcmp(pa->pid, pb->pid);
}

int any_io(void)
{
    for (int i = 0; i < n; i++)
        if (procs[i].io_burst > 0) return 1;
    return 0;
}

/* -----------------------------------------------------------------------
 * Event-driven simulation engine
 * ----------------------------------------------------------------------- */

/* Ready queue: indices of processes currently in READY state */
#define RQ_MAX 1024
static int rq[RQ_MAX];
static int rq_size = 0;

static void rq_add(int idx)
{
    if (rq_size < RQ_MAX) rq[rq_size++] = idx;
}

static void rq_remove(int idx)
{
    for (int i = 0; i < rq_size; i++) {
        if (rq[i] == idx) {
            rq[i] = rq[--rq_size];
            return;
        }
    }
}

void run_with_io(const char *algo_name,
                 int (*select_next)(int time),
                 int preemptive)
{
    reset();

    eq_init();
    rq_size = 0;

    /* Push ARRIVAL events for all processes */
    for (int i = 0; i < n; i++) {
        Event e;
        e.time     = procs[i].arrival;
        e.type     = EVENT_ARRIVAL;
        e.proc_idx = i;
        eq_push(e);
    }

    int cpu_proc  = -1;         /* index of process currently on CPU, -1 = idle */
    int cpu_start = 0;          /* time when current process got CPU             */
    char last_pid[10];
    last_pid[0] = '\0';
    int done = 0;

    while (!eq_empty() || cpu_proc != -1) {
        if (eq_empty()) break;  /* safety guard */

        Event ev = eq_pop();
        int   t  = ev.time;
        int   p  = ev.proc_idx;

        switch (ev.type) {

        case EVENT_ARRIVAL:
            procs[p].ready_since = t;
            rq_add(p);

            if (cpu_proc == -1) {
                /* CPU idle – dispatch */
                int nxt = select_next(t);
                if (nxt != -1) {
                    rq_remove(nxt);
                    int t2 = do_ctx_switch(t, last_pid, procs[nxt].pid);
                    if (procs[nxt].response == -1)
                        procs[nxt].response = t2 - procs[nxt].arrival;
                    procs[nxt].waiting += t2 - procs[nxt].ready_since;
                    cpu_proc  = nxt;
                    cpu_start = t2;
                    last_pid[0] = '\0';

                    Event burst_ev;
                    burst_ev.time     = t2 + procs[nxt].remaining;
                    burst_ev.type     = EVENT_CPU_BURST_END;
                    burst_ev.proc_idx = nxt;
                    eq_push(burst_ev);
                }
            } else if (preemptive) {
                /* Check if new arrival should preempt current */
                int nxt = select_next(t);
                if (nxt != -1 && nxt != cpu_proc) {
                    /* Preempt: record partial run */
                    procs[cpu_proc].remaining -= (t - cpu_start);
                    if (procs[cpu_proc].remaining < 0)
                        procs[cpu_proc].remaining = 0;
                    gantt_add(procs[cpu_proc].pid, cpu_start, t);
                    /* Remove stale CPU_BURST_END event by pushing preempted back to RQ */
                    procs[cpu_proc].ready_since = t;
                    rq_add(cpu_proc);

                    /* Remove selected from ready queue */
                    rq_remove(nxt);

                    int t2 = do_ctx_switch(t, procs[cpu_proc].pid, procs[nxt].pid);
                    if (procs[nxt].response == -1)
                        procs[nxt].response = t2 - procs[nxt].arrival;
                    procs[nxt].waiting += t2 - procs[nxt].ready_since;
                    cpu_proc  = nxt;
                    cpu_start = t2;

                    /* Push new CPU_BURST_END */
                    Event burst_ev;
                    burst_ev.time     = t2 + procs[nxt].remaining;
                    burst_ev.type     = EVENT_CPU_BURST_END;
                    burst_ev.proc_idx = nxt;
                    eq_push(burst_ev);
                }
            }
            break;

        case EVENT_CPU_BURST_END:
            /* Ignore stale events (process was preempted) */
            if (cpu_proc != p) break;

            gantt_add(procs[p].pid, cpu_start, t);
            strncpy(last_pid, procs[p].pid, sizeof(last_pid) - 1);
            last_pid[sizeof(last_pid) - 1] = '\0';
            cpu_proc = -1;

            if (procs[p].io_burst > 0) {
                /* Send to I/O */
                procs[p].remaining = 0;
                Event io_ev;
                io_ev.time     = t + procs[p].io_burst;
                io_ev.type     = EVENT_IO_END;
                io_ev.proc_idx = p;
                eq_push(io_ev);
            } else {
                /* Process finished */
                procs[p].finished   = 1;
                procs[p].completion = t;
                procs[p].turnaround = t - procs[p].arrival;
                done++;
            }

            /* Dispatch next from ready queue */
            {
                int nxt = select_next(t);
                if (nxt != -1) {
                    rq_remove(nxt);
                    int t2 = do_ctx_switch(t, last_pid, procs[nxt].pid);
                    if (procs[nxt].response == -1)
                        procs[nxt].response = t2 - procs[nxt].arrival;
                    procs[nxt].waiting += t2 - procs[nxt].ready_since;
                    cpu_proc  = nxt;
                    cpu_start = t2;
                    last_pid[0] = '\0';

                    Event burst_ev;
                    burst_ev.time     = t2 + procs[nxt].remaining;
                    burst_ev.type     = EVENT_CPU_BURST_END;
                    burst_ev.proc_idx = nxt;
                    eq_push(burst_ev);
                }
            }
            break;

        case EVENT_IO_END:
            procs[p].ready_since = t;
            rq_add(p);

            if (cpu_proc == -1) {
                int nxt = select_next(t);
                if (nxt != -1) {
                    rq_remove(nxt);
                    int t2 = do_ctx_switch(t, last_pid, procs[nxt].pid);
                    if (procs[nxt].response == -1)
                        procs[nxt].response = t2 - procs[nxt].arrival;
                    procs[nxt].waiting += t2 - procs[nxt].ready_since;
                    cpu_proc  = nxt;
                    cpu_start = t2;
                    last_pid[0] = '\0';

                    Event burst_ev;
                    burst_ev.time     = t2 + procs[nxt].remaining;
                    burst_ev.type     = EVENT_CPU_BURST_END;
                    burst_ev.proc_idx = nxt;
                    eq_push(burst_ev);
                }
            } else if (preemptive) {
                int nxt = select_next(t);
                if (nxt != -1 && nxt != cpu_proc) {
                    procs[cpu_proc].remaining -= (t - cpu_start);
                    if (procs[cpu_proc].remaining < 0)
                        procs[cpu_proc].remaining = 0;
                    gantt_add(procs[cpu_proc].pid, cpu_start, t);
                    procs[cpu_proc].ready_since = t;
                    rq_add(cpu_proc);

                    rq_remove(nxt);
                    int t2 = do_ctx_switch(t, procs[cpu_proc].pid, procs[nxt].pid);
                    if (procs[nxt].response == -1)
                        procs[nxt].response = t2 - procs[nxt].arrival;
                    procs[nxt].waiting += t2 - procs[nxt].ready_since;
                    cpu_proc  = nxt;
                    cpu_start = t2;

                    Event burst_ev;
                    burst_ev.time     = t2 + procs[nxt].remaining;
                    burst_ev.type     = EVENT_CPU_BURST_END;
                    burst_ev.proc_idx = nxt;
                    eq_push(burst_ev);
                }
            }
            break;

        case EVENT_TIMER_EXPIRED:
            /* Ignore stale timer events */
            if (cpu_proc != p) break;

            gantt_add(procs[p].pid, cpu_start, t);
            strncpy(last_pid, procs[p].pid, sizeof(last_pid) - 1);
            last_pid[sizeof(last_pid) - 1] = '\0';
            cpu_proc = -1;

            if (procs[p].remaining > 0) {
                procs[p].ready_since = t;
                rq_add(p);
            }

            {
                int nxt = select_next(t);
                if (nxt != -1) {
                    rq_remove(nxt);
                    int t2 = do_ctx_switch(t, last_pid, procs[nxt].pid);
                    if (procs[nxt].response == -1)
                        procs[nxt].response = t2 - procs[nxt].arrival;
                    procs[nxt].waiting += t2 - procs[nxt].ready_since;
                    cpu_proc  = nxt;
                    cpu_start = t2;
                    last_pid[0] = '\0';

                    Event burst_ev;
                    burst_ev.time     = t2 + procs[nxt].remaining;
                    burst_ev.type     = EVENT_CPU_BURST_END;
                    burst_ev.proc_idx = nxt;
                    eq_push(burst_ev);
                }
            }
            break;

        default:
            break;
        }
    }

    /* Compute turnaround / waiting for processes that finished */
    (void)done;
    for (int i = 0; i < n; i++) {
        if (procs[i].finished) {
            procs[i].turnaround = procs[i].completion - procs[i].arrival;
            /* waiting already accumulated incrementally; subtract io_burst */
            procs[i].waiting -= procs[i].io_burst;
            if (procs[i].waiting < 0) procs[i].waiting = 0;
        }
    }

    print_results(algo_name);
}
