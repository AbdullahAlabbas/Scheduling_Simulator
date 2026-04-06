#ifndef SCHEDULERS_H
#define SCHEDULERS_H

/* Single-core schedulers */
void fcfs(void);
void sjf(void);
void round_robin(void);
void priority_sched(void);
void priority_preemptive(void);
void mlfq(void);

/* Multi-core variants — only called when num_cores > 1 */
void mc_fcfs(void);
void mc_sjf(void);
void mc_round_robin(void);
void mc_priority(void);

#endif /* SCHEDULERS_H */
