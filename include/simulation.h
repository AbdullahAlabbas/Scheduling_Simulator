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

#endif /* SIMULATION_H */
