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
        int  arr, burst, prio;
        if (sscanf(p, "%9s %d %d %d", pid, &arr, &burst, &prio) == 4) {
            strncpy(procs[n].pid, pid, sizeof(procs[n].pid) - 1);
            procs[n].pid[sizeof(procs[n].pid) - 1] = '\0';
            procs[n].arrival  = arr;
            procs[n].burst    = burst;
            procs[n].priority = prio;
            n++;
        }
    }
    fclose(fp);

    if (n == 0) {
        fprintf(stderr, "Error: no processes found in '%s'\n", filename);
        exit(1);
    }
}
