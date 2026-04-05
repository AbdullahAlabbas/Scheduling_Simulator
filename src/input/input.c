#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "input.h"
#include "globals.h"

void read_input(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: cannot open file '%s'\n", filename);
        exit(1);
    }

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        /* skip leading whitespace, blank lines, and comments */
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\r') continue;

        /* directives */
        if (strncmp(p, "quantum", 7) == 0) {
            sscanf(p + 7, "%d", &quantum);
            continue;
        }
        if (strncmp(p, "context_switch", 14) == 0) {
            sscanf(p + 14, "%d", &ctx_overhead);
            continue;
        }

        /* process line */
        if (n >= MAX_PROC) continue;
        char pid[10];
        int  arr, burst, io, prio;
        int  fields = sscanf(p, "%9s %d %d %d %d", pid, &arr, &burst, &io, &prio);
        if (fields == 5) {
            strncpy(procs[n].pid, pid, sizeof(procs[n].pid) - 1);
            procs[n].pid[sizeof(procs[n].pid) - 1] = '\0';
            procs[n].arrival  = arr;
            procs[n].burst    = burst;
            procs[n].io_burst = io;
            procs[n].priority = prio;
            n++;
        } else if (fields == 4) {
            /* backward compatible: 4 fields = PID Arrival CPU Priority, no IO */
            strncpy(procs[n].pid, pid, sizeof(procs[n].pid) - 1);
            procs[n].pid[sizeof(procs[n].pid) - 1] = '\0';
            procs[n].arrival  = arr;
            procs[n].burst    = burst;
            procs[n].io_burst = 0;
            procs[n].priority = io;  /* 4th field is priority in old format */
            n++;
        }
    }
    fclose(fp);

    if (n == 0) {
        fprintf(stderr, "Error: no processes found in '%s'\n", filename);
        exit(1);
    }
}
