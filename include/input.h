#ifndef INPUT_H
#define INPUT_H

/* Reads the workload file and populates the global process table.
   Format per line:  PID  ArrivalTime  BurstTime  Priority
   Directives:       quantum <N>  |  context_switch <N>
   Lines starting with '#' are ignored. */
void read_input(const char *filename);

#endif /* INPUT_H */
