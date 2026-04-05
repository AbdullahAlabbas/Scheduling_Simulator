#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "schedulers.h"
#include "globals.h"
#include "simulation.h"
#include "output.h"

/* MLFQ: 3-level multi-level feedback queue
 *   Queue 0: quantum=2  (highest priority)
 *   Queue 1: quantum=4
 *   Queue 2: FCFS       (lowest priority, run to completion)
 *
 * Rules:
 *   - New process enters Queue 0.
 *   - If a process uses its full quantum in queue N, it moves to queue N+1.
 *   - If a process does I/O (io_burst>0) and returns, boost back to Queue 0.
 *   - Always run highest non-empty queue.
 *   - Context switch overhead applied on process switch.
 */

#define MLFQ_LEVELS  3
#define Q0_QUANTUM   2
#define Q1_QUANTUM   4
/* Q2 = FCFS (no quantum limit) */

typedef struct {
    int items[MAX_PROC * 4];
    int front, back, size;
} SimpleQueue;

static void sq_init(SimpleQueue *q) { q->front = 0; q->back = 0; q->size = 0; }
static int  sq_empty(const SimpleQueue *q) { return q->size == 0; }
static void sq_push(SimpleQueue *q, int val) {
    int cap = MAX_PROC * 4;
    q->items[q->back] = val;
    q->back = (q->back + 1) % cap;
    q->size++;
}
static int sq_pop(SimpleQueue *q) {
    int cap = MAX_PROC * 4;
    int val = q->items[q->front];
    q->front = (q->front + 1) % cap;
    q->size--;
    return val;
}

void mlfq(void)
{
    reset();
    qsort(procs, (size_t)n, sizeof(Process), cmp_arrival);

    SimpleQueue queues[MLFQ_LEVELS];
    for (int i = 0; i < MLFQ_LEVELS; i++) sq_init(&queues[i]);

    int  mlfq_level[MAX_PROC];   /* current queue level for each process */
    int  io_end_time[MAX_PROC];  /* time when I/O finishes (0 = not in I/O) */
    int  in_io[MAX_PROC];
    int  in_queue[MAX_PROC];
    int  arrived[MAX_PROC];
    int  did_io[MAX_PROC];       /* 1 = already performed I/O burst */

    for (int i = 0; i < n; i++) {
        mlfq_level[i]  = 0;
        io_end_time[i] = 0;
        in_io[i]       = 0;
        in_queue[i]    = 0;
        arrived[i]     = 0;
        did_io[i]      = 0;
    }

    int  time = 0, done = 0, next_arr = 0;
    char last_pid[10];
    last_pid[0] = '\0';

    /* Enqueue processes that arrive at time 0 */
    while (next_arr < n && procs[next_arr].arrival <= time) {
        sq_push(&queues[0], next_arr);
        in_queue[next_arr] = 1;
        arrived[next_arr]  = 1;
        next_arr++;
    }

    int max_iter = 0;
    for (int i = 0; i < n; i++)
        max_iter += procs[i].burst + procs[i].io_burst + procs[i].arrival + 100;
    max_iter += 1000;

    while (done < n && max_iter-- > 0) {

        /* Handle I/O completions */
        for (int i = 0; i < n; i++) {
            if (in_io[i] && io_end_time[i] <= time) {
                in_io[i] = 0;
                if (procs[i].remaining == 0) {
                    /* No more CPU work after I/O: process is fully done */
                    procs[i].finished   = 1;
                    procs[i].completion = io_end_time[i];
                    procs[i].turnaround = io_end_time[i] - procs[i].arrival;
                    done++;
                } else {
                    /* Return to Queue 0 (I/O boost) */
                    mlfq_level[i]        = 0;
                    procs[i].ready_since = io_end_time[i] > time ? io_end_time[i] : time;
                    sq_push(&queues[0], i);
                    in_queue[i] = 1;
                }
            }
        }

        /* Enqueue newly arrived processes into Queue 0 */
        while (next_arr < n && procs[next_arr].arrival <= time) {
            if (!arrived[next_arr]) {
                sq_push(&queues[0], next_arr);
                in_queue[next_arr]    = 1;
                arrived[next_arr]     = 1;
                procs[next_arr].ready_since = time;
            }
            next_arr++;
        }

        /* Find highest non-empty queue */
        int level = -1;
        for (int l = 0; l < MLFQ_LEVELS; l++) {
            if (!sq_empty(&queues[l])) { level = l; break; }
        }

        if (level == -1) {
            /* All queues empty – find next event */
            int next_t = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!procs[i].finished && !arrived[i] && procs[i].arrival < next_t)
                    next_t = procs[i].arrival;
                if (in_io[i] && io_end_time[i] < next_t)
                    next_t = io_end_time[i];
            }
            if (next_t == INT_MAX) break;
            gantt_add("IDLE", time, next_t);
            last_pid[0] = '\0';
            time = next_t;
            continue;
        }

        int idx = sq_pop(&queues[level]);
        in_queue[idx] = 0;

        /* Context switch */
        if (last_pid[0] != '\0' && strcmp(last_pid, procs[idx].pid) != 0)
            time = do_ctx_switch(time, last_pid, procs[idx].pid);

        /* Accumulate waiting time */
        procs[idx].waiting += time - procs[idx].ready_since;

        if (procs[idx].response == -1)
            procs[idx].response = time - procs[idx].arrival;

        /* Determine quantum for this level */
        int q = (level == 0) ? Q0_QUANTUM :
                (level == 1) ? Q1_QUANTUM :
                               procs[idx].remaining;  /* FCFS: run to completion */

        int run = (procs[idx].remaining < q) ? procs[idx].remaining : q;

        /* Run and handle arrivals / I/O completions mid-slice */
        int slice_start = time;
        int slice_end   = time + run;

        gantt_add(procs[idx].pid, slice_start, slice_end);
        time                  = slice_end;
        procs[idx].remaining -= run;

        strncpy(last_pid, procs[idx].pid, sizeof(last_pid) - 1);
        last_pid[sizeof(last_pid) - 1] = '\0';

        /* Enqueue processes that arrived during this slice */
        while (next_arr < n && procs[next_arr].arrival <= time) {
            if (!arrived[next_arr]) {
                sq_push(&queues[0], next_arr);
                in_queue[next_arr]    = 1;
                arrived[next_arr]     = 1;
                procs[next_arr].ready_since = time;
            }
            next_arr++;
        }

        /* Check I/O completions after slice */
        for (int i = 0; i < n; i++) {
            if (in_io[i] && io_end_time[i] <= time) {
                in_io[i] = 0;
                if (procs[i].remaining == 0) {
                    procs[i].finished   = 1;
                    procs[i].completion = io_end_time[i];
                    procs[i].turnaround = io_end_time[i] - procs[i].arrival;
                    done++;
                } else {
                    mlfq_level[i]        = 0;
                    procs[i].ready_since = io_end_time[i] > time ? io_end_time[i] : time;
                    sq_push(&queues[0], i);
                    in_queue[i] = 1;
                }
            }
        }

        if (procs[idx].remaining == 0) {
            /* Check if process has I/O (one-time only) */
            if (procs[idx].io_burst > 0 && !did_io[idx]) {
                did_io[idx]      = 1;
                in_io[idx]       = 1;
                io_end_time[idx] = time + procs[idx].io_burst;
                /* Process will return to Queue 0 after I/O */
            } else {
                procs[idx].finished   = 1;
                procs[idx].completion = time;
                procs[idx].turnaround = time - procs[idx].arrival;
                done++;
            }
        } else {
            /* Process used full quantum; demote if not already at lowest level */
            if (run == q && level < MLFQ_LEVELS - 1)
                mlfq_level[idx] = level + 1;
            procs[idx].ready_since = time;
            sq_push(&queues[mlfq_level[idx]], idx);
            in_queue[idx] = 1;
        }
    }

    print_results("MLFQ");
}
