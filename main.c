#include <stdio.h>
#include "input.h"
#include "schedulers.h"
#include "globals.h"

int main(int argc, char *argv[])
{
    const char *filename = (argc > 1) ? argv[1] : "workload.txt";

    read_input(filename);

    printf("CPU Scheduling Simulator\n");
    printf("Processes: %d  |  RR Quantum: %d  |  Context-Switch Overhead: %d\n\n",
           n, quantum, ctx_overhead);

    fcfs();
    sjf();
    round_robin();
    priority_sched();

    return 0;
}
