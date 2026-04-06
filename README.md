# CPU Scheduling Simulator

**ICS 433 – Operating Systems | Project Phase 2 | Group 4**

A CPU scheduling simulator written in C that reads a workload file and simulates six classic scheduling algorithms. For each algorithm it produces an ASCII Gantt chart, a per-process metrics table, and a summary of overall performance statistics.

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
├── main.c                          Entry point
├── Makefile                        Build system
├── workload.txt                    Mixed workload (I/O + CPU)
├── workload2.txt                   CPU-intensive workload (no I/O)
├── workload3.txt                   I/O-intensive workload
├── include/                        All header files
│   ├── types.h                     Shared structs (Process, GanttEntry) and constants
│   ├── globals.h                   Extern declarations for shared global state
│   ├── input.h                     Input module interface
│   ├── simulation.h                Simulation helpers + run_with_io engine
│   ├── event_engine.h              Min-heap event queue for event-driven simulation
│   ├── schedulers.h                Scheduler module interface
│   ├── metrics.h                   Metrics module interface
│   ├── output.h                    Output module interface
│   └── csv.h                       CSV export interface
├── src/
│   ├── core/
│   │   ├── globals.c               Global variable definitions
│   │   ├── simulation.c            Simulation helpers + run_with_io engine
│   │   └── event_engine.c          Min-heap event queue implementation
│   ├── input/
│   │   └── input.c                 Reads and parses the workload file
│   ├── schedulers/
│   │   ├── fcfs.c                  First Come First Served
│   │   ├── sjf.c                   Shortest Job First (non-preemptive)
│   │   ├── round_robin.c           Round Robin
│   │   ├── priority.c              Priority Scheduling (non-preemptive, with aging)
│   │   ├── priority_preemptive.c   Priority Scheduling (preemptive)
│   │   └── mlfq.c                  Multi-Level Feedback Queue
│   ├── metrics/
│   │   └── metrics.c               Computes avg wait, turnaround, CPU utilization, etc.
│   └── output/
│       ├── output.c                Prints the Gantt chart and results table
│       └── csv.c                   CSV export implementation
└── build/                          Compiled object files (auto-generated, do not edit)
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

# Run with the default workload file (runs ALL algorithms)
make run

# Remove compiled files
make clean
```

---

## CLI Usage

```bash
# Run all algorithms (default)
./scheduler --algo=ALL --input=workload.txt

# Run a specific algorithm
./scheduler --algo=FCFS --input=workload.txt
./scheduler --algo=SJF --input=workload.txt
./scheduler --algo=RR --quantum=3 --input=workload.txt
./scheduler --algo=PRIORITY --input=workload.txt
./scheduler --algo=PRIORITY_P --input=workload.txt   # preemptive
./scheduler --algo=MLFQ --input=workload.txt

# Export results to CSV
./scheduler --algo=ALL --input=workload.txt --csv=results.csv

# Override quantum on command line
./scheduler --algo=RR --quantum=2 --input=workload3.txt
```

If no `--algo` flag is given, all algorithms run. If no `--input` flag is given, `workload.txt` is used.

---

## Input File Format

Each line is either a directive or a process entry. Lines starting with `#` are comments.

```
# directives
quantum         <N>    # time slice for Round Robin and MLFQ (default: 1)
context_switch  <N>    # overhead added on every process switch (default: 0)

# processes: PID  ArrivalTime  CPUBurst  IOBurst  Priority
P1   0   7   3   2
P2   2   5   0   1    # IOBurst=0 means no I/O
```

| Field | Description |
|---|---|
| PID | Process name (up to 9 characters) |
| ArrivalTime | Time unit when the process enters the ready queue |
| CPUBurst | Total CPU time the process needs |
| IOBurst | I/O time after CPU burst completes (0 = no I/O) |
| Priority | Lower number means higher priority (used by Priority Scheduling) |

**Backward compatibility:** 4-field format (`PID Arrival CPU Priority`) is still supported — `IOBurst` defaults to 0.

### I/O Semantics
- A process performs I/O **once** after completing its CPU burst (if `IOBurst > 0`).
- Turnaround time = `completion_time - arrival_time` (includes I/O time).
- Waiting time = time spent in the READY state only (I/O time does not count).

### Sample Workload Files

**`workload.txt`** — mixed: 5 processes, some with I/O, quantum=3, ctx_switch=1

**`workload2.txt`** — CPU-intensive: 6 processes, no I/O, quantum=4, ctx_switch=1

**`workload3.txt`** — I/O-intensive: 5 processes, all with I/O, quantum=2, ctx_switch=1

---

## Scheduling Algorithms

### 1. FCFS – First Come First Served
Processes run in the order they arrive. No preemption. Simple but can cause long waiting times for short processes stuck behind long ones (convoy effect).

### 2. SJF – Shortest Job First (Non-Preemptive)
Among all processes that have arrived, the one with the shortest burst time is selected next. Ties are broken by arrival time. Minimizes average waiting time but requires knowing burst times in advance.

### 3. Round Robin
Each process gets a fixed time slice (`quantum`). If it does not finish within the slice it goes back to the end of the ready queue. Fair to all processes and gives good response times, at the cost of more context switches. The quantum can be overridden with `--quantum=N`.

### 4. Priority Scheduling (Non-Preemptive, with Aging)
Among all arrived processes, the one with the lowest priority number runs to completion. Ties are broken by arrival time.

**Aging**: every 10 time units a process has waited in the ready queue, its effective priority number decreases by 1 (i.e., its priority increases). This prevents starvation of low-priority processes. The effective priority resets when the process gets CPU.

### 5. Priority Scheduling (Preemptive)
Same as non-preemptive priority, but when a new process with a lower priority number arrives it immediately preempts the currently running process. The preempted process returns to the ready queue with its remaining burst time preserved. Supports I/O: a process performing I/O does not hold the CPU.

### 6. MLFQ – Multi-Level Feedback Queue
Three-level queue with the following rules:

| Queue | Quantum | Description |
|---|---|---|
| Q0 | 2 | Highest priority (new processes enter here) |
| Q1 | 4 | Medium priority |
| Q2 | FCFS | Lowest priority (run to completion) |

- A new process enters **Queue 0**.
- If a process uses its **full quantum** in queue N, it is demoted to queue N+1.
- If a process completes I/O and returns to the ready state, it is **boosted back to Queue 0**.
- The scheduler always runs the highest non-empty queue.
- Context switch overhead is applied on every process switch.

---

## Event-Driven Engine

An internal min-heap event queue (`src/core/event_engine.c`) powers the `run_with_io()` simulation function. It handles four event types:

| Event | Meaning |
|---|---|
| `EVENT_ARRIVAL` | Process enters the ready queue |
| `EVENT_CPU_BURST_END` | Process finishes its CPU burst |
| `EVENT_IO_END` | Process finishes its I/O operation |
| `EVENT_TIMER_EXPIRED` | Round Robin quantum expired |

The engine is available for use by any scheduler that needs I/O-aware event-driven simulation.

---

## CSV Export

When `--csv=<filename>` is specified, the simulator writes results to a CSV file after each algorithm run:

```
Algorithm,PID,Arrival,Burst,IOBurst,Waiting,Turnaround,Response,AvgWait,AvgTurnaround,AvgResponse,CPUUtil,Throughput,ContextSwitches
```

The file is created/overwritten at startup (header written once), and each algorithm appends its rows.

---

## Output

For each algorithm the simulator prints:

**1. ASCII Gantt Chart** — shows which process (or `CS` for context switch, `IDLE` for idle CPU) occupied the CPU at each time unit.

```
  +------+------+------+------+------+
  |  P1  |  CS  |  P2  |  CS  |  P3  |
  +------+------+------+------+------+
  0      7      8      13     14     17
```

**2. Per-Process Table**

| Field | Description |
|---|---|
| Arrival | Time the process entered the ready queue |
| Burst | Total CPU time required |
| Waiting | Time spent waiting in the ready queue (excludes I/O time) |
| Turnaround | Total time from arrival to completion (includes I/O time) |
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

## Multi-Core Scheduling

The simulator supports symmetric multi-processing with up to 8 cores via the `--cores=N` flag.

### CLI flag

```bash
--cores=N    # Number of CPU cores (default: 1, max: 8)
```

When `N=1` (the default), behaviour is identical to the existing single-core schedulers — no code paths are changed.

### How it works

When `--cores=N` is specified with `N > 1`, the simulator uses an event-driven multi-core engine (`src/core/multicore.c`) with a **global shared ready queue**:

- All `N` cores draw from one common ready queue.
- On each dispatch event the scheduler picks the best eligible process (one that is in the ready queue and not already running on another core) and assigns it to the first idle core.
- Cores operate independently but share the process table; a process can only run on one core at a time.
- Context-switch overhead is applied per-core whenever that core switches to a different process.
- Each core records its own Gantt chart row (`mc_gantt[core_id][]`).

### Supported algorithms

| Algorithm | Multi-core support |
|---|---|
| FCFS | Yes (`mc_fcfs`) |
| SJF | Yes (`mc_sjf`) |
| Round Robin | Yes (`mc_round_robin`) |
| Priority | Yes (`mc_priority`) |
| Priority (Preemptive) | Single-core only |
| MLFQ | Single-core only |

### Example commands

```bash
# 2-core FCFS
./scheduler --algo=FCFS --cores=2 --input=workload.txt

# 2-core Round Robin with quantum override
./scheduler --algo=RR --cores=2 --quantum=3 --input=workload.txt

# Run all multi-core algorithms
./scheduler --algo=ALL --cores=2 --input=workload2.txt

# 4-core SJF
./scheduler --algo=SJF --cores=4 --input=workload2.txt
```

### Multi-core output

One Gantt chart row is printed per core, followed by the standard per-process table and summary statistics.  CPU utilisation is computed as:

```
CPU Utilization = (total busy time across all cores) / (total_time × num_cores) × 100
```

---

## Demo Script

Run these commands in order to demonstrate every feature.

### 1. Show the input format
```bash
cat workload.txt
```

### 2. Run all algorithms on the mixed workload
```bash
./scheduler --algo=ALL --input=workload.txt
```

### 3. Compare across all 3 workloads
```bash
./scheduler --algo=ALL --input=workload2.txt
./scheduler --algo=ALL --input=workload3.txt
```

### 4. Run individual algorithms with CLI flags
```bash
./scheduler --algo=FCFS --input=workload.txt
./scheduler --algo=SJF --input=workload.txt
./scheduler --algo=RR --quantum=2 --input=workload.txt
./scheduler --algo=PRIORITY --input=workload.txt
./scheduler --algo=PRIORITY_P --input=workload.txt
./scheduler --algo=MLFQ --input=workload.txt
```

### 5. Show I/O bursts (event-driven engine)
```bash
./scheduler --algo=FCFS --input=workload3.txt
```

### 6. Show multi-core scheduling
```bash
./scheduler --algo=ALL --cores=2 --input=workload.txt
```

### 7. Show CSV export
```bash
./scheduler --algo=ALL --input=workload.txt --csv=results.csv
cat results.csv
```

### 8. Show project structure
```bash
ls include/
ls src/schedulers/
```

---

## Constraints and Assumptions

- Malformed input lines are silently skipped.
- Burst times are exact and known in advance (simplified simulation).
- Context switch overhead is applied on every process switch; no overhead on transitions from idle.
- I/O is performed at most once per process (after its CPU burst).
- Lower priority number = higher priority in all Priority-based algorithms.
- Round Robin enqueues newly arrived processes after the current slice completes.
- MLFQ uses the `quantum` directive only for its own internal quantums (Q0=2, Q1=4); the directive value affects the RR algorithm, not MLFQ.
