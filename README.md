# CPU Scheduling Simulator

**ICS 433 – Operating Systems | Project Phase 2 | Group 4**

A CPU scheduling simulator written in C that reads a workload file and simulates four classic scheduling algorithms. For each algorithm it produces an ASCII Gantt chart, a per-process metrics table, and a summary of overall performance statistics.

---

## Group Members

| Student ID | Name | Section |
|---|---|---|
| 202156190 | Abdullah Al Abbas | 51 |
| 202164350 | Mohammed Al Hamood | 51 |
| 202177650 | Reda Alali | 54 |
| 202164610 | Alridha Al Maden | 54 |

---

## Project Structure

```
Scheduling_Simulator/
├── main.c                   Entry point
├── Makefile                 Build system
├── workload.txt             Sample input file
├── include/                 All header files
│   ├── types.h              Shared structs (Process, GanttEntry) and constants
│   ├── globals.h            Extern declarations for shared global state
│   ├── input.h              Input module interface
│   ├── simulation.h         Simulation module interface
│   ├── schedulers.h         Scheduler module interface
│   ├── metrics.h            Metrics module interface
│   └── output.h             Output module interface
├── src/
│   ├── core/
│   │   ├── globals.c        Global variable definitions (process table, Gantt array)
│   │   └── simulation.c     Simulation helpers: reset, gantt_add, do_ctx_switch
│   ├── input/
│   │   └── input.c          Reads and parses the workload file
│   ├── schedulers/
│   │   ├── fcfs.c           First Come First Served
│   │   ├── sjf.c            Shortest Job First (non-preemptive)
│   │   ├── round_robin.c    Round Robin
│   │   └── priority.c       Priority Scheduling (non-preemptive)
│   ├── metrics/
│   │   └── metrics.c        Computes avg wait, turnaround, CPU utilization, etc.
│   └── output/
│       └── output.c         Prints the Gantt chart and results table
└── build/                   Compiled object files (auto-generated, do not edit)
```

---

## How to Build and Run

### Requirements
- GCC (any version supporting C11)
- GNU Make

### Commands

```bash
# Build
make

# Run with the default workload file
make run

# Run with a custom workload file
./scheduler my_workload.txt

# Remove compiled files
make clean
```

---

## Input File Format

Each line is either a directive or a process entry. Lines starting with `#` are comments.

```
# directives
quantum         <N>    # time slice for Round Robin (default: 1)
context_switch  <N>    # overhead added on every process switch (default: 0)

# processes: PID  ArrivalTime  BurstTime  Priority
P1   0   8   3
P2   1   4   1
P3   2   9   2
```

- **PID** — process name (up to 9 characters)
- **ArrivalTime** — time unit when the process enters the ready queue
- **BurstTime** — total CPU time the process needs
- **Priority** — lower number means higher priority (used by Priority Scheduling only)

### Example (`workload.txt`)

```
# CPU Scheduling Simulator - Sample Workload
quantum 3
context_switch 1

P1  0  8  3
P2  1  4  1
P3  2  9  2
P4  3  5  4
P5  4  2  5
```

---

## Scheduling Algorithms

### 1. FCFS – First Come First Served
Processes run in the order they arrive. No preemption. Simple but can cause long waiting times for short processes stuck behind long ones (convoy effect).

### 2. SJF – Shortest Job First (Non-Preemptive)
Among all processes that have arrived, the one with the shortest burst time is selected next. Ties are broken by arrival time. Minimizes average waiting time but requires knowing burst times in advance.

### 3. Round Robin
Each process gets a fixed time slice (`quantum`). If it does not finish within the slice it goes back to the end of the ready queue. Fair to all processes and gives good response times, at the cost of more context switches.

### 4. Priority Scheduling (Non-Preemptive)
Among all arrived processes, the one with the lowest priority number runs to completion. Ties are broken by arrival time. Can cause starvation for low-priority processes.

> All algorithms share the same input so their results can be compared directly.

---

## Output

For each algorithm the simulator prints:

**1. ASCII Gantt Chart** — shows which process (or `CS` for context switch, `IDLE` for idle CPU) occupied the CPU at each time unit.

```
  +------+------+------+------+------+------+------+------+------+
  |  P1  |  CS  |  P2  |  CS  |  P3  |  CS  |  P4  |  CS  |  P5  |
  +------+------+------+------+------+------+------+------+------+
  0      8      9      13     14     23     24     29     30     32
```

**2. Per-Process Table**

| Field | Description |
|---|---|
| Arrival | Time the process entered the ready queue |
| Burst | Total CPU time required |
| Waiting | Time spent waiting in the ready queue |
| Turnaround | Total time from arrival to completion |
| Response | Time from arrival to first CPU access |

**3. Summary Statistics**

| Metric | Description |
|---|---|
| Avg Waiting Time | Average waiting time across all processes |
| Avg Turnaround Time | Average turnaround time across all processes |
| Avg Response Time | Average response time across all processes |
| CPU Utilization | Percentage of time CPU was executing a process |
| Throughput | Number of processes completed per time unit |
| Context Switches | Number of times the CPU switched between processes |

---

## Constraints and Assumptions

- The input file must follow the format described above; malformed lines are silently skipped.
- Burst times are treated as exact and known in advance (simplified simulation).
- Context switch overhead is a fixed value applied on every process switch; no overhead is added when transitioning from idle to a process.
- SJF and Priority are non-preemptive — a running process always finishes its burst.
- Lower priority number = higher priority in Priority Scheduling.
- Round Robin enqueues newly arrived processes after the current slice completes, before re-enqueueing the running process.
