#include <stdio.h>
#include <string.h>
#include "input.h"
#include "schedulers.h"
#include "globals.h"
#include "csv.h"

int main(int argc, char *argv[])
{
    const char *filename  = "workload.txt";
    const char *algo      = "ALL";
    int         cli_quantum = -1;  /* -1 = not set on command line */
    int         cli_cores   = 1;

    /* Parse command-line flags */
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--input=", 8) == 0) {
            filename = argv[i] + 8;
        } else if (strncmp(argv[i], "--algo=", 7) == 0) {
            algo = argv[i] + 7;
        } else if (strncmp(argv[i], "--quantum=", 10) == 0) {
            cli_quantum = 0;
            sscanf(argv[i] + 10, "%d", &cli_quantum);
        } else if (strncmp(argv[i], "--cores=", 8) == 0) {
            cli_cores = 1;
            sscanf(argv[i] + 8, "%d", &cli_cores);
            if (cli_cores < 1) cli_cores = 1;
            if (cli_cores > MAX_CORES) cli_cores = MAX_CORES;
        } else if (strncmp(argv[i], "--csv=", 6) == 0) {
            strncpy(csv_output, argv[i] + 6, sizeof(csv_output) - 1);
            csv_output[sizeof(csv_output) - 1] = '\0';
        } else {
            /* Legacy: positional first argument treated as input file */
            if (i == 1 && argv[i][0] != '-') {
                filename = argv[i];
            }
        }
    }

    read_input(filename);

    /* Override quantum from command line if provided */
    if (cli_quantum > 0) quantum = cli_quantum;

    /* Set number of cores */
    num_cores = cli_cores;

    printf("CPU Scheduling Simulator\n");
    printf("Processes: %d  |  Cores: %d  |  RR Quantum: %d  |  Context-Switch Overhead: %d\n\n",
           n, num_cores, quantum, ctx_overhead);

    /* Initialize CSV file if requested */
    if (csv_output[0] != '\0')
        csv_write_header(csv_output);

    if (num_cores > 1) {
        /* Multi-core mode */
        if (strcmp(algo, "FCFS") == 0 || strcmp(algo, "ALL") == 0) mc_fcfs();
        if (strcmp(algo, "SJF")  == 0 || strcmp(algo, "ALL") == 0) mc_sjf();
        if (strcmp(algo, "RR")   == 0 || strcmp(algo, "ALL") == 0) mc_round_robin();
        if (strcmp(algo, "PRIORITY") == 0 || strcmp(algo, "ALL") == 0) mc_priority();
        /* PRIORITY_P and MLFQ remain single-core only */
        if (strcmp(algo, "PRIORITY_P") == 0) priority_preemptive();
        if (strcmp(algo, "MLFQ")       == 0) mlfq();
    } else {
        /* Single-core mode — unchanged */
        if (strcmp(algo, "FCFS") == 0) {
            fcfs();
        } else if (strcmp(algo, "SJF") == 0) {
            sjf();
        } else if (strcmp(algo, "RR") == 0) {
            round_robin();
        } else if (strcmp(algo, "PRIORITY") == 0) {
            priority_sched();
        } else if (strcmp(algo, "PRIORITY_P") == 0) {
            priority_preemptive();
        } else if (strcmp(algo, "MLFQ") == 0) {
            mlfq();
        } else {
            /* ALL: run every algorithm */
            fcfs();
            sjf();
            round_robin();
            priority_sched();
            priority_preemptive();
            mlfq();
        }
    }

    return 0;
}
