#ifndef SIMULATION_H
#define SIMULATION_H

/* Reset all computed fields (remaining, waiting, etc.) before each algorithm run. */
void reset(void);

/* Append an entry to the Gantt chart. */
void gantt_add(const char *pid, int start, int end);

/* Insert a context-switch entry if switching to a different process.
   Returns the updated time (time + ctx_overhead when a switch occurs). */
int  do_ctx_switch(int time, const char *last_pid, const char *next_pid);

/* qsort comparator: sort by arrival time, break ties by PID. */
int  cmp_arrival(const void *a, const void *b);

/* Check if any process has io_burst > 0. */
int  any_io(void);

/* Run event-driven simulation for algorithms that need I/O support.
   algo_name   - name string passed to print_results
   select_next - callback: given current time, returns index of next process
                 to run from ready queue, or -1 if none
   preemptive  - 1 = allow preemption when higher-priority process arrives */
void run_with_io(const char *algo_name,
                 int (*select_next)(int time),
                 int preemptive);

#endif /* SIMULATION_H */
