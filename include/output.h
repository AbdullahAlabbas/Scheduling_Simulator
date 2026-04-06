#ifndef OUTPUT_H
#define OUTPUT_H

/* Print the ASCII Gantt chart for the current run. */
void print_gantt(void);

/* Print the Gantt chart, per-process table, and summary metrics. */
void print_results(const char *algo_name);

/* Print one Gantt row per core, then the per-process table and summary
   metrics for a multi-core run. */
void print_multicore_results(const char *algo_name);

#endif /* OUTPUT_H */
