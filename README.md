# OSLab — CPU Scheduling Algorithm Simulator

## What Is This Project For?

This repository contains **Operating Systems Lab (`OSLab`)** experiments, featuring [`cpu_scheduler.c`](cpu_scheduler.c) — an interactive C simulator for **6 classic OS CPU scheduling algorithms**:

1. **FCFS (First-Come, First-Served)** — Non-preemptive; executes processes strictly in order of arrival time (`AT`).
2. **SJF (Shortest Job First)** — Non-preemptive; picks the ready process with the smallest burst time (`BT`).
3. **SRTF (Shortest Remaining Time First)** — Preemptive SJF; checks at every `1`-unit tick if a newly arrived process has less remaining time (`rem`).
4. **Priority (Non-Preemptive)** — Picks the ready process with the highest priority (**lower number = higher priority**).
5. **Priority (Preemptive)** — Preempts the running process if a higher-priority process arrives.
6. **Round Robin (RR)** — Preemptive time-sliced scheduling using a circular ready queue and a configurable time quantum (`q`).

It is built for learning and comparing how different CPU schedulers affect **Waiting Time (WT)**, **Turnaround Time (TAT)**, **Response Time (RT)**, **CPU Utilization**, and **Context Switches**.

---

## Formulas & Metrics

| Metric | Meaning | Formula |
| :--- | :--- | :--- |
| **AT** | Arrival Time | User / sample input |
| **BT** | Burst Time | Total CPU time required |
| **PR** | Priority (`lower = higher`) | User / sample input |
| **CT** | Completion Time | Clock time when process finishes |
| **TAT** | Turnaround Time | `CT - AT` |
| **WT** | Waiting Time | `TAT - BT` |
| **RT** | Response Time | `First CPU Time - AT` |
| **CPU %** | CPU Utilization | `(Total Busy Time / Total Timeline) * 100` |
| **CS** | Context Switches | Switches between consecutive non-idle segments |

---

## Line-by-Line Code Explanation (`cpu_scheduler.c`)

- **Lines 1–14 (Headers & Limits):**
  - Includes `<stdio.h>`, `<stdlib.h>`, `<string.h>`, and `<limits.h>` (for `INT_MAX`).
  - Defines `MAX_P` (`50` max processes) and `MAX_SEG` (`5000` max Gantt chart segments).
- **Lines 16–33 (Data Structures & Globals):**
  - `Proc` (lines 16–20): Stores inputs (`pid`, `at`, `bt`, `pr`), runtime state (`rem` remaining burst, `first` first CPU start time initialized to `-1`), and computed outputs (`ct`, `wt`, `tat`, `rt`).
  - `Seg` (line 22): Represents one Gantt chart slice (`pid`, `start`, `end`), where `pid = -1` denotes `IDLE` CPU time.
  - `Result` (lines 24–28): Holds summary averages (`awt`, `atat`, `art`), `util`, and `ctx` (context switches) for one algorithm.
  - `enum` (line 30): Constants `FCFS`, `SJF`, `SRTF`, `PRIO_NP`, `PRIO_P`, `RR`.
  - `gantt[]` and `gcount` (lines 32–33): Global array storing the timeline segments of the current simulation.
- **Lines 36–84 (Gantt Chart Helpers):**
  - `add_seg()` (lines 36–45): Skips zero/negative intervals (`e <= s`). If the previous segment has the same `pid` and ends at `s`, it merges them (`gantt[gcount-1].end = e`) so preemptive `1`-unit ticks form clean blocks.
  - `print_gantt()` (lines 47–84): Draws the top border, centered process labels (`P1`, `P2`, or `IDLE`), bottom border, and aligned timestamps below each box (clamping box width between `5` and `11` characters).
- **Lines 88–106 (Selection Helpers):**
  - `sort_by_arrival()` (lines 88–95): Bubble-sorts process indices `ord[]` by arrival time `at` (used by Round Robin).
  - `key_of()` (lines 98–106): Returns the comparison key for choosing the next ready process (`at` for FCFS, `bt` for SJF, `rem` for SRTF, `pr` for Priority).
- **Lines 108–162 (`simulate()` — Core Engine):**
  - Lines 110–112: Copies input `orig` into `p`, resets `rem = bt`, `first = -1`, and `gcount = 0`.
  - **Round Robin branch (lines 114–133):** Uses a circular queue `q[MAX_P + 1]`. Enqueues arrivals up to time `t`; if the queue is empty, jumps `t` to the next arrival and records an `IDLE` segment (`-1`). Otherwise pops a process, runs for `min(rem, quantum)`, enqueues any processes that arrived during that slice **before** re-enqueueing the preempted process (if `rem > 0`), or marks `ct = t` when finished.
  - **FCFS / SJF / SRTF / Priority branch (lines 134–155):** Sets `preemptive = 1` for `SRTF` and `PRIO_P`. At each step, picks the ready process (`at <= t` and `rem > 0`) with the smallest `key_of()` (breaking ties by earlier `at`). If none is ready, jumps to the earliest future arrival (`IDLE`). Runs `1` unit if preemptive, or `rem` units if non-preemptive.
  - Lines 156–161: Computes `tat`, `wt`, and `rt` for every process.
- **Lines 164–202 (Summary & Formatting):**
  - `summarize()` (lines 164–177): Computes `awt`, `atat`, `art`, `util` (`100.0 * busy / total`), and `ctx` (adjacent non-idle segments).
  - `print_table()` (lines 179–190): Prints the per-process table (`PID`, `AT`, `BT`, `PR`, `CT`, `TAT`, `WT`, `RT`) and summary stats.
  - `algo_name()` (lines 192–202): Maps the enum ID to a readable name (formatting `RR (q=...)`).
- **Lines 204–232 (Execution Modes):**
  - `run_one()` (lines 204–212): Runs a single chosen algorithm and prints its Gantt chart and table.
  - `compare_all()` (lines 214–232): Runs all 6 algorithms on the same input, prints the side-by-side comparison table, and reports the winners for `Best Avg WT`, `Best Avg TAT`, and `Best Avg RT`.
- **Lines 235–269 (Validated Input & Sample Data):**
  - `read_int()` (lines 235–245): Loops until a valid integer in `[lo, hi]` is entered, clearing invalid input from `stdin`.
  - `input_processes()` (lines 247–259): Reads `1`–`50` processes (`AT`, `BT`, `PR`) from the user.
  - `load_sample()` (lines 262–269): Loads 5 built-in sample processes (`P1`–`P5`) for instant testing.
- **Lines 271–295 (`main()`):**
  - Runs the interactive menu loop (`1` enter processes, `2` load sample data, `3–8` individual algorithms, `9` compare all, `0` exit), prompting for `Time quantum` when Round Robin or Compare All is selected.

---

## Build & Run

```bash
gcc -Wall -o cpu_scheduler cpu_scheduler.c
./cpu_scheduler        # Linux / macOS
cpu_scheduler.exe      # Windows
```

### Sample Data (`Option 2`)

| Process | AT | BT | Priority |
| :--- | :---: | :---: | :---: |
| `P1` | 0 | 8 | 3 |
| `P2` | 1 | 4 | 1 |
| `P3` | 2 | 9 | 4 |
| `P4` | 3 | 5 | 2 |
| `P5` | 4 | 2 | 5 |

---

## Output Screenshot

Output from running `cpu_scheduler.exe` with the built-in sample dataset (`Option 2`), Round Robin (`Option 8`, `q = 2`), and Compare All (`Option 9`, `q = 2`):

![CPU Scheduling Simulator Output](output_screenshot.png)

---

## Contributors

- [@tdzoro](https://github.com/tdzoro)
