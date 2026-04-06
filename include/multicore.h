#ifndef MULTICORE_H
#define MULTICORE_H

/* Run a multi-core simulation using a global shared ready queue.
   algo_name   : display name (passed to print_multicore_results)
   select_next : callback — given current time, exclude[] array of proc indices
                 currently running on other cores, and nexclude (the count),
                 returns the index of the next process to dispatch from the
                 ready queue, or -1 if the ready queue is empty / no eligible
                 process exists.
   quantum     : 0  = run to completion (FCFS / SJF / Priority)
                 >0 = time-slice (Round Robin) */
void run_multicore(const char *algo_name,
                   int (*select_next)(int time, int *exclude, int nexclude),
                   int quantum);

#endif /* MULTICORE_H */
