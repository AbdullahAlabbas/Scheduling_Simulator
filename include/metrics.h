#ifndef METRICS_H
#define METRICS_H

typedef struct {
    double avg_wait;
    double avg_turnaround;
    double avg_response;
    double cpu_utilization;  /* percentage */
    double throughput;       /* processes per time unit */
    int    context_switches;
} Metrics;

/* Compute aggregate metrics from the current process table and Gantt chart. */
Metrics compute_metrics(void);

#endif /* METRICS_H */
