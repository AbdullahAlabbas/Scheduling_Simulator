#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

BOLD='\033[1m'
GREEN='\033[0;32m'
CYAN='\033[0;36m'
YELLOW='\033[1;33m'
NC='\033[0m'

echo -e "${BOLD}${GREEN}"
echo "============================================================"
echo "  CPU SCHEDULING SIMULATOR — COMPREHENSIVE DEMO"
echo "  ICS 433 - Operating Systems | Group 4"
echo "============================================================"
echo -e "${NC}"

# ============================================================
# SECTION 1: BUILD
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 1] BUILDING THE PROJECT${NC}"
echo -e "${YELLOW}SAY: I contributed to the overall planning and coordination of the project,"
echo "helping define the simulator structure and integrate the main components."
echo "Let me first build the project from clean.${NC}"
echo ""
make clean 2>/dev/null || true
make
echo ""

# ============================================================
# SECTION 2: PROJECT STRUCTURE
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 2] PROJECT STRUCTURE${NC}"
echo -e "${YELLOW}SAY: The project follows a clean modular layout. I helped organize"
echo "the code into separate directories: src/core/ for the simulation engine,"
echo "src/schedulers/ for all six algorithms, src/metrics/ for performance"
echo "computation, src/output/ for Gantt charts and CSV export, and include/"
echo "for all header files. This made the project maintainable and easy to navigate.${NC}"
echo ""
echo "=== Project tree ==="
find . -maxdepth 3 -not -path './.git/*' -not -path './build/*' -not -name '.DS_Store' | sort
echo ""

# ============================================================
# SECTION 3: WORKLOAD FILES
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 3] WORKLOAD FILES${NC}"
echo -e "${YELLOW}SAY: We prepared three workload files to test different scheduling scenarios:"
echo "workload.txt for mixed CPU and I/O, workload2.txt for CPU-intensive"
echo "(no I/O), and workload3.txt for I/O-intensive workloads. Each file has"
echo "a quantum directive, context switch overhead, and process entries with"
echo "PID, arrival time, CPU burst, I/O burst, and priority.${NC}"
echo ""
for wl in workload.txt workload2.txt workload3.txt; do
    echo "--- $wl ---"
    cat "$wl"
    echo ""
done

# ============================================================
# SECTION 4: ALL ALGORITHMS — ALL WORKLOADS
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 4] RUNNING ALL 6 SCHEDULING ALGORITHMS ON ALL 3 WORKLOADS${NC}"
echo -e "${YELLOW}SAY: I ran the simulator across all three workloads testing all six"
echo "scheduling algorithms. For each run I reviewed the ASCII Gantt charts"
echo "to verify correct scheduling order, checked per-process metrics like"
echo "waiting time, turnaround time, and response time, and confirmed the"
echo "summary statistics — CPU utilization, throughput, and context switches"
echo "— were mathematically correct.${NC}"
echo ""

for wl in workload.txt workload2.txt workload3.txt; do
    echo "================================================"
    echo "  ALL algorithms — $wl"
    echo "================================================"
    ./scheduler --algo=ALL --input="$wl"
    echo ""
done

# ============================================================
# SECTION 5: INDIVIDUAL ALGORITHM COMPARISON
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 5] INDIVIDUAL ALGORITHM COMPARISON${NC}"
echo -e "${YELLOW}SAY: Running each algorithm individually lets us compare their behavior."
echo "FCFS shows the convoy effect — short processes wait behind long ones."
echo "SJF minimizes average waiting time by running the shortest burst first."
echo "Round Robin demonstrates how quantum size affects context switch frequency."
echo "Priority scheduling shows how aging prevents starvation of low-priority"
echo "processes. MLFQ demonstrates priority boosting after I/O completion."
echo "Comparing across workloads reveals how each algorithm handles different"
echo "process mixes — CPU-heavy vs I/O-heavy vs balanced.${NC}"
echo ""
./scheduler --algo=FCFS --input=workload.txt
echo "---"
./scheduler --algo=SJF --input=workload.txt
echo "---"
./scheduler --algo=RR --quantum=2 --input=workload.txt
echo "---"
./scheduler --algo=RR --quantum=3 --input=workload.txt
echo "---"
./scheduler --algo=PRIORITY --input=workload.txt
echo "---"
./scheduler --algo=PRIORITY_P --input=workload.txt
echo "---"
./scheduler --algo=MLFQ --input=workload.txt
echo ""

# ============================================================
# SECTION 6: MULTI-CORE SCHEDULING
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 6] MULTI-CORE SCHEDULING (2 CORES)${NC}"
echo -e "${YELLOW}SAY: The simulator supports symmetric multi-processing with up to 8 cores."
echo "Each core gets its own Gantt chart row, and they share a global ready queue."
echo "Multi-core demonstrates how parallel execution reduces average waiting and"
echo "turnaround times compared to single-core.${NC}"
echo ""
./scheduler --algo=ALL --cores=2 --input=workload.txt
echo ""

# ============================================================
# SECTION 7: CSV EXPORT
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 7] CSV EXPORT${NC}"
echo -e "${YELLOW}SAY: The simulator can export results to CSV for further analysis"
echo "in spreadsheets or for generating charts. Each row contains the algorithm"
echo "name, per-process metrics, and summary statistics.${NC}"
echo ""
./scheduler --algo=ALL --input=workload.txt --csv=results.csv
cat results.csv
echo ""

# ============================================================
# SECTION 8: PROJECT DELIVERABLES
# ============================================================
echo -e "${BOLD}${CYAN}[SECTION 8] PROJECT DELIVERABLES${NC}"
echo -e "${YELLOW}SAY: We organized our phase deliverables in the phases/ directory"
echo "and prepared all submission materials. The report documents the system"
echo "design, implementation details, experimental results, and analysis of"
echo "each scheduling algorithm's behavior.${NC}"
echo ""
echo "=== Phase deliverables ==="
ls -l phases/
echo ""
echo "=== Source files ==="
ls -l src/schedulers/
echo ""

echo -e "${BOLD}${GREEN}"
echo "============================================================"
echo "  DEMO COMPLETE — ALL RUNS SUCCEEDED"
echo "============================================================"
echo -e "${NC}"
