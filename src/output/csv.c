#include <stdio.h>
#include "csv.h"
#include "globals.h"
#include "metrics.h"

void csv_write_header(const char *filename)
{
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Warning: cannot create CSV file '%s'\n", filename);
        return;
    }
    fprintf(fp, "Algorithm,PID,Arrival,Burst,IOBurst,Waiting,Turnaround,"
                "Response,AvgWait,AvgTurnaround,AvgResponse,"
                "CPUUtil,Throughput,ContextSwitches\n");
    fclose(fp);
}

void csv_append_result(const char *filename, const char *algo_name)
{
    FILE *fp = fopen(filename, "a");
    if (!fp) {
        fprintf(stderr, "Warning: cannot open CSV file '%s' for append\n", filename);
        return;
    }

    Metrics m = compute_metrics();

    for (int i = 0; i < n; i++) {
        fprintf(fp, "%s,%s,%d,%d,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f,%.4f,%d\n",
                algo_name,
                procs[i].pid,
                procs[i].arrival,
                procs[i].burst,
                procs[i].io_burst,
                procs[i].waiting,
                procs[i].turnaround,
                procs[i].response,
                m.avg_wait,
                m.avg_turnaround,
                m.avg_response,
                m.cpu_utilization,
                m.throughput,
                m.context_switches);
    }

    fclose(fp);
}
